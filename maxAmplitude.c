#include "maxAmplitude.h"
#include "normalNoises.h"

size_t getCoordinatesWithinTolerance(const NormalNoiseConfiguration *const configuration, uint64_t worldseed, double tolerance, Pos *const existingCoordinatesList, size_t existingCoordinatesListCapacity, Pos *const coordinates, size_t coordinatesCapacity) {
    // TODO: Add existingCoordinatesList and existingCoordinatesListCapacity support

    PerlinNoise octaves[MAX_NORMAL_NOISE_OCTAVES];

	// Global PRNG
	Xoroshiro globalRandom, aRandom, bRandom;
    xSetSeed(&globalRandom, worldseed);
    uint64_t worldseedLo = xNextLong(&globalRandom);
    uint64_t worldseedHi = xNextLong(&globalRandom);

	// Octave A PRNG
	globalRandom.lo = worldseedLo ^ configuration->noiseHash.lo;
	globalRandom.hi = worldseedHi ^ configuration->noiseHash.hi;
	uint64_t aLo = xNextLong(&globalRandom);
	uint64_t aHi = xNextLong(&globalRandom);

	// A.0, a/b
    const OctaveConfiguration *const a0Configuration = &configuration->octaves[0];
	aRandom.lo = aLo ^ a0Configuration->hash.lo;
	aRandom.hi = aHi ^ a0Configuration->hash.hi;
	octaves[0].a = 256.*xNextDouble(&aRandom);
	double fractionalPart = octaves[0].b = 256.*xNextDouble(&aRandom);
	// Isolate fractional part
	fractionalPart -= floor(fractionalPart);
	// FILTER 1: Check that A0.b's decimal part falls within tolerance of one of the five ideal sample values.
	size_t a0ABCBitmap = 0;
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		double residual = fabs(fractionalPart - IDEAL_PERLIN_FRACTIONS[i]);
		if (residual > tolerance) continue;
		// If passing, add to bitmap
		a0ABCBitmap |= UINT64_C(1) << (i + 5);
	}
	// If none pass, end
	if (likely(!a0ABCBitmap)) return 0;

	// Octave B PRNG
	uint64_t bLo = xNextLong(&globalRandom);
	uint64_t bHi = xNextLong(&globalRandom);

	// B.0, a/b
    const OctaveConfiguration *const b0Configuration = &configuration->octaves[1];
	bRandom.lo = bLo ^ b0Configuration->hash.lo;
	bRandom.hi = bHi ^ b0Configuration->hash.hi;
	octaves[1].a = 256.*xNextDouble(&bRandom);
	fractionalPart = octaves[1].b = 256.*xNextDouble(&bRandom);
	// Isolate fractional part
	fractionalPart -= floor(fractionalPart);
	// FILTER 2: check that B0.b's decimal part falls within tolerance of one of the five ideal sample values.
	size_t b0ABCBitmap = 0;
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		double residual = fabs(fractionalPart - IDEAL_PERLIN_FRACTIONS[i]);
		if (residual > tolerance) continue;
		// If passing, add to bitmap
		b0ABCBitmap |= UINT64_C(1) << (i + 5);
	}
	// If none pass, end
	if (likely(!b0ABCBitmap)) return 0;

	const OctaveCardinalConfiguration *const b0ConfigurationX = &b0Configuration->x;
	fractionalPart = octaves[1].a;
	// Isolate fractional part
	fractionalPart -= floor(fractionalPart);
	int32_t xOffsets[sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS)];
	// FILTER 3: check that B0.a's decimal part falls within tolerance of one of the five ideal sample values.
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		int32_t xOffset = xOffsets[i] = getOptimalSamplingMultiple(fractionalPart, IDEAL_PERLIN_FRACTIONS[i], b0ConfigurationX->period, b0ConfigurationX->numeratorInverseModPeriod);
		double residual = fabs(fractionalPart + b0ConfigurationX->numerator/b0ConfigurationX->period*xOffset - IDEAL_PERLIN_FRACTIONS[i]);
		if (residual > tolerance) continue;
		b0ABCBitmap |= UINT64_C(1) << (i + 10);
	}
	if (!(b0ABCBitmap & 0b111110000000000)) return 0;

	// B.0, c
	const OctaveCardinalConfiguration *const b0ConfigurationZ = &b0Configuration->z;
	fractionalPart = octaves[1].c = 256.*xNextDouble(&bRandom);
	fractionalPart -= floor(fractionalPart);
	int32_t zOffsets[sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS)];
	// FILTER 4: check that B0.c's decimal part falls within tolerance of one of the five ideal sample values.
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		int32_t zOffset = zOffsets[i] = getOptimalSamplingMultiple(fractionalPart, IDEAL_PERLIN_FRACTIONS[i], b0ConfigurationZ->period, b0ConfigurationZ->numeratorInverseModPeriod);
		double residual = fabs(fractionalPart + b0ConfigurationZ->numerator/b0ConfigurationZ->period*zOffset - IDEAL_PERLIN_FRACTIONS[i]);
		if (residual > tolerance) continue;
		b0ABCBitmap |= UINT64_C(1) << (i + 0);
	}
	if (!(b0ABCBitmap & 0b11111)) return 0;

	// FILTER 5: check that any B0.a+b+c cases match one of the 24 required patterns
	size_t b0PatternBitmap = 0;
	for (size_t i = 0; i < sizeof(IDEAL_ABCS_AS_BITMAPS)/sizeof(*IDEAL_ABCS_AS_BITMAPS); ++i) {
		if ((b0ABCBitmap & IDEAL_ABCS_AS_BITMAPS[i]) != IDEAL_ABCS_AS_BITMAPS[i]) continue;
		b0PatternBitmap |= UINT64_C(1) << i;
	}
	if (!b0PatternBitmap) return 0;

	const OctaveCardinalConfiguration *const a0ConfigurationX = &a0Configuration->x;
	fractionalPart = octaves[0].a;
	fractionalPart -= floor(fractionalPart);
	// FILTER 6: check that A0.a's decimal part falls within tolerance of one of the five ideal sample values, AND the A0 x-offset is a divisor of the B0 x-offset.
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		int32_t xOffset = getOptimalSamplingMultiple(fractionalPart, IDEAL_PERLIN_FRACTIONS[i], a0ConfigurationX->period, a0ConfigurationX->numeratorInverseModPeriod);
        if (xOffset != xOffsets[i] % a0ConfigurationX->period) continue;
		double residual = fabs(fractionalPart + a0ConfigurationX->numerator/a0ConfigurationX->period*xOffset - IDEAL_PERLIN_FRACTIONS[i]);
		if (residual > tolerance) continue;
		a0ABCBitmap |= UINT64_C(1) << (i + 10);
	}
	if (!(a0ABCBitmap & 0b111110000000000)) return 0;

	// A.0, c
	const OctaveCardinalConfiguration *const a0ConfigurationZ = &a0Configuration->z;
	fractionalPart = octaves[0].c = 256.*xNextDouble(&aRandom);
	fractionalPart -= floor(fractionalPart);
	// FILTER 7: check that A0.c's decimal part falls within tolerance of one of the five ideal sample values, AND the A0 z-offset is a divisor of the B0 z-offset.
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		int32_t zOffset = getOptimalSamplingMultiple(fractionalPart, IDEAL_PERLIN_FRACTIONS[i], a0ConfigurationZ->period, a0ConfigurationZ->numeratorInverseModPeriod);
        if (zOffset != zOffsets[i] % a0ConfigurationZ->period) continue;
		double residual = fabs(fractionalPart + a0ConfigurationZ->numerator/a0ConfigurationZ->period*zOffset - IDEAL_PERLIN_FRACTIONS[i]);
		if (residual > tolerance) continue;
		a0ABCBitmap |= UINT64_C(1) << (i + 0);
	}
	if (!(a0ABCBitmap & 0b11111)) return 0;

	// FILTER 8: check that any A0.a+b+c cases match one of the 24 required patterns
	size_t a0PatternBitmap = 0;
	for (size_t i = 0; i < sizeof(IDEAL_ABCS_AS_BITMAPS)/sizeof(*IDEAL_ABCS_AS_BITMAPS); ++i) {
		if ((a0ABCBitmap & IDEAL_ABCS_AS_BITMAPS[i]) != IDEAL_ABCS_AS_BITMAPS[i]) continue;
		a0PatternBitmap |= UINT64_C(1) << i;
	}
	if (!a0PatternBitmap) return 0;

	// B.0, shuffling
    uint8_t *idx = octaves[1].d;
    for (size_t i = 0; i < 256; i++) idx[i] = i;
    for (int32_t i = 0; i < 256; i++) {
        int j = xNextInt(&bRandom, 256 - i) + i;
        uint8_t n = idx[i];
        idx[i] = idx[j];
        idx[j] = n;
    }
    idx[256] = idx[0];

	// FILTER 9: check if any valid B0 a+b+c patterns, and any coordinates, can return
	// the pattern's required d selections
	uint8_t bInteger = (uint8_t)floor(octaves[1].b);
	// Pos interimCoordinates[MAX_COORDINATES];
	Pos interimCoordinates[coordinatesCapacity];
	size_t interimCoordinatesSize = 0;
	for (size_t i = 0; i < sizeof(IDEAL_ABCS)/sizeof(*IDEAL_ABCS); ++i) {
		if (!(b0PatternBitmap & (UINT64_C(1) << i))) continue;
		Pos3 idealOffsets = IDEAL_ABCS[i];

		if (configuration->shouldReverseCoordinates) {
			for (uint32_t aInteger = 0; aInteger < 256; ++aInteger) {
				vec2 v1 = {
					idx[aInteger] + bInteger,
					idx[aInteger+1] + bInteger
				};
				vec2 v2 = {
					idx[v1.a],
					idx[v1.a+1]
				};
				vec2 v3 = {
					idx[v1.b],
					idx[v1.b+1]
				};
				for (uint32_t cInteger = 0; cInteger < 256; ++cInteger) {
					uint8_t t1 = v2.a + cInteger;
					vec2 v4 = {
						idx[t1],
						idx[t1+1]
					};
					uint8_t t2 = v2.b + cInteger;
					vec2 v5 = {
						idx[t2],
						idx[t2+1]
					};
					uint8_t t3 = v3.a + cInteger;
					vec2 v6 = {
						idx[t3],
						idx[t3+1]
					};
					uint8_t t4 = v3.b + cInteger;
					vec2 v7 = {
						idx[t4],
						idx[t4+1]
					};

					// TODO: Test if v4.a, v4.b, v5.a, v5.b, v6.a, v6.b, v7.a, v7.b match d-values
					// for current ABC pattern. If not, continue.

					// TODO: Recover x/z coordinates with suitable offset from aInteger/cInteger values?
				}
			}
		} else {
			int32_t startingX = (int32_t)ceil((double)(-WORLD_HALF_LENGTH - xOffsets[idealOffsets.x])/b0ConfigurationX->period)*b0ConfigurationX->period + xOffsets[idealOffsets.x];
			int32_t startingZ = (int32_t)ceil((double)(-WORLD_HALF_LENGTH - zOffsets[idealOffsets.z])/b0ConfigurationZ->period)*b0ConfigurationZ->period + zOffsets[idealOffsets.z];
			for (int32_t x = startingX; x < WORLD_HALF_LENGTH; x += b0ConfigurationX->period) {
				uint8_t aInteger = (uint8_t)floor(b0ConfigurationX->numerator/b0ConfigurationX->period*x + octaves[1].a);
				vec2 v1 = {
					idx[aInteger] + bInteger,
					idx[aInteger+1] + bInteger
				};
				vec2 v2 = {
					idx[v1.a],
					idx[v1.a+1]
				};
				vec2 v3 = {
					idx[v1.b],
					idx[v1.b+1]
				};
				for (int32_t z = startingZ; z < WORLD_HALF_LENGTH; z += b0ConfigurationZ->period) {
					uint8_t cInteger = (uint8_t)floor(b0ConfigurationZ->numerator/b0ConfigurationZ->period*z + octaves[1].c);
					uint8_t t1 = v2.a + cInteger;
					vec2 v4 = {
						idx[t1],
						idx[t1+1]
					};
					uint8_t t2 = v2.b + cInteger;
					vec2 v5 = {
						idx[t2],
						idx[t2+1]
					};
					uint8_t t3 = v3.a + cInteger;
					vec2 v6 = {
						idx[t3],
						idx[t3+1]
					};
					uint8_t t4 = v3.b + cInteger;
					vec2 v7 = {
						idx[t4],
						idx[t4+1]
					};
					// TODO: Test if v4.a, v4.b, v5.a, v5.b, v6.a, v6.b, v7.a, v7.b match d-values
					// for current ABC pattern. If not, continue.

					// if (interimCoordinatesSize >= MAX_COORDINATES) goto L_stop_B0_coordinates_early;
					if (interimCoordinatesSize >= coordinatesCapacity) goto L_stop_B0_coordinates_early;
					interimCoordinates[interimCoordinatesSize++] = (Pos){x, z};
				}
			}
		}
	}
	L_stop_B0_coordinates_early: ;
	if (!interimCoordinatesSize) return 0;

	// A.0, shuffling
    idx = octaves[0].d;
    for (size_t i = 0; i < 256; i++) idx[i] = i;
    for (int32_t i = 0; i < 256; i++) {
        int j = xNextInt(&aRandom, 256 - i) + i;
        uint8_t n = idx[i];
        idx[i] = idx[j];
        idx[j] = n;
    }
    idx[256] = idx[0];

	// FILTER 10: check if any valid A0 a+b+c patterns can return the pattern's required
	// d selections at any of the coordinates
	bInteger = (uint8_t)floor(octaves[0].b);
	size_t coordinatesSize = 0;
	for (size_t j = 0; j < interimCoordinatesSize; ++j) {
		Pos coordinate = interimCoordinates[j];
		// TODO: Rederive what pattern the coordinate would correspond to.
		// If it is then not in aPatternBitmap, continue.

		uint8_t aInteger = (uint8_t)floor(a0ConfigurationX->numerator/a0ConfigurationX->period*coordinate.x + octaves[0].a);
		uint8_t cInteger = (uint8_t)floor(a0ConfigurationZ->numerator/a0ConfigurationZ->period*coordinate.z + octaves[0].c);

		vec2 v1 = {
			idx[aInteger] + bInteger,
			idx[aInteger+1] + bInteger
		};
		vec2 v2 = {
			idx[v1.a],
			idx[v1.a+1]
		};
		vec2 v3 = {
			idx[v1.b],
			idx[v1.b+1]
		};
		uint8_t t1 = v2.a + cInteger;
		vec2 v4 = {
			idx[t1],
			idx[t1+1]
		};
		uint8_t t2 = v2.b + cInteger;
		vec2 v5 = {
			idx[t2],
			idx[t2+1]
		};
		uint8_t t3 = v3.a + cInteger;
		vec2 v6 = {
			idx[t3],
			idx[t3+1]
		};
		uint8_t t4 = v3.b + cInteger;
		vec2 v7 = {
			idx[t4],
			idx[t4+1]
		};
		// TODO: Test if v4.a, v4.b, v5.a, v5.b, v6.a, v6.b, v7.a, v7.b match d-values
		// for current ABC pattern. If not, continue.

		if (coordinatesSize >= coordinatesCapacity) goto L_stop_A0_coordinates_early;
		coordinates[coordinatesSize++] = (Pos){coordinate.x, coordinate.z};
	}
	L_stop_A0_coordinates_early: ;

	// Return coordinates
	return coordinatesSize;
}

// static inline size_t filterCoordinatesWithinTolerance(const NormalNoiseConfiguration *const configuration, uint64_t worldseed, Pos *const originalCoordinates, size_t originalCoordinatesCapacity, double tolerance, Pos *const newCoordinates, size_t newCoordinatesCapacity) {

// 	yo -= floor(yo);
// 	bool sat2_0 = fabs(yo - IDEAL_PERLIN_FRACTIONS[0]) <= tolerance;
// 	bool sat2_1 = fabs(yo - IDEAL_PERLIN_FRACTIONS[1]) <= tolerance;
// 	bool sat2_2 = fabs(yo - IDEAL_PERLIN_FRACTIONS[2]) <= tolerance;
// 	bool sat2_3 = fabs(yo - IDEAL_PERLIN_FRACTIONS[3]) <= tolerance;
// 	bool sat2_4 = fabs(yo - IDEAL_PERLIN_FRACTIONS[4]) <= tolerance;
// 	if (!sat2_0 && !sat2_1 && !sat2_2 && !sat2_3 && !sat2_4) return false;

// 	xo -= floor(xo);
// 	zo -= floor(zo);
// 	int32_t idealMultiple1_0 = getOptimalSamplingMultiple(xo, IDEAL_PERLIN_FRACTIONS[0], period, numeratorMultiplicativeInverse);
// 	int32_t idealMultiple1_1 = getOptimalSamplingMultiple(xo, IDEAL_PERLIN_FRACTIONS[1], period, numeratorMultiplicativeInverse);
// 	int32_t idealMultiple1_2 = getOptimalSamplingMultiple(xo, IDEAL_PERLIN_FRACTIONS[2], period, numeratorMultiplicativeInverse);
// 	int32_t idealMultiple1_3 = getOptimalSamplingMultiple(xo, IDEAL_PERLIN_FRACTIONS[3], period, numeratorMultiplicativeInverse);
// 	int32_t idealMultiple1_4 = getOptimalSamplingMultiple(xo, IDEAL_PERLIN_FRACTIONS[4], period, numeratorMultiplicativeInverse);
// 	int32_t idealMultiple3_0 = getOptimalSamplingMultiple(zo, IDEAL_PERLIN_FRACTIONS[0], period, numeratorMultiplicativeInverse);
// 	int32_t idealMultiple3_1 = getOptimalSamplingMultiple(zo, IDEAL_PERLIN_FRACTIONS[1], period, numeratorMultiplicativeInverse);
// 	int32_t idealMultiple3_2 = getOptimalSamplingMultiple(zo, IDEAL_PERLIN_FRACTIONS[2], period, numeratorMultiplicativeInverse);
// 	int32_t idealMultiple3_3 = getOptimalSamplingMultiple(zo, IDEAL_PERLIN_FRACTIONS[3], period, numeratorMultiplicativeInverse);
// 	int32_t idealMultiple3_4 = getOptimalSamplingMultiple(zo, IDEAL_PERLIN_FRACTIONS[4], period, numeratorMultiplicativeInverse);

// 	const double fraction = (double)numerator/(double)period;
// 	bool sat1_0 = fabs(xo + fraction*idealMultiple1_0 - IDEAL_PERLIN_FRACTIONS[0]) <= tolerance;
// 	bool sat1_1 = fabs(xo + fraction*idealMultiple1_1 - IDEAL_PERLIN_FRACTIONS[1]) <= tolerance;
// 	bool sat1_2 = fabs(xo + fraction*idealMultiple1_2 - IDEAL_PERLIN_FRACTIONS[2]) <= tolerance;
// 	bool sat1_3 = fabs(xo + fraction*idealMultiple1_3 - IDEAL_PERLIN_FRACTIONS[3]) <= tolerance;
// 	bool sat1_4 = fabs(xo + fraction*idealMultiple1_4 - IDEAL_PERLIN_FRACTIONS[4]) <= tolerance;
// 	bool sat3_0 = fabs(zo + fraction*idealMultiple3_0 - IDEAL_PERLIN_FRACTIONS[0]) <= tolerance;
// 	bool sat3_1 = fabs(zo + fraction*idealMultiple3_1 - IDEAL_PERLIN_FRACTIONS[1]) <= tolerance;
// 	bool sat3_2 = fabs(zo + fraction*idealMultiple3_2 - IDEAL_PERLIN_FRACTIONS[2]) <= tolerance;
// 	bool sat3_3 = fabs(zo + fraction*idealMultiple3_3 - IDEAL_PERLIN_FRACTIONS[3]) <= tolerance;
// 	bool sat3_4 = fabs(zo + fraction*idealMultiple3_4 - IDEAL_PERLIN_FRACTIONS[4]) <= tolerance;

// 	return (sat1_2 && (
// 		((sat2_0 || sat2_4) && (sat3_1 || sat3_3)) || ((sat2_1 || sat2_3) && (sat3_0 || sat3_4))
// 	)) || (sat2_2 && (
// 		((sat1_0 || sat1_4) && (sat3_1 || sat3_3)) || ((sat1_1 || sat1_3) && (sat3_0 || sat3_4))
// 	)) || (sat3_2 && (
// 		((sat1_0 || sat1_4) && (sat2_1 || sat2_3)) || ((sat1_1 || sat1_3) && (sat2_0 || sat2_4))
// 	));
// }