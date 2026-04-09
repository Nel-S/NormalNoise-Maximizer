#define DEBUG 0

#include "maxAmplitude.h"
#if DEBUG
	#include <stdio.h>
#endif

// From Cubiomes
STRUCT(vec2) {
	uint8_t a, b;
};

/* Finds the best sampling index `x` in [0, period - 1] such that
   constant + (numerator/period)*x ~ desiredValue (modulo 1). Returns -1 if x is not within
   the specified tolerance of desiredValue, or x otherwise.
*/
static inline int32_t getBestOffsetInPeriod(double constant, double desiredValue, int64_t period, int32_t numeratorMultiplicativeInverse, double tolerance) {
	// Shared interim term for both residual and best offset
	double intermediateTerm = round(period*(desiredValue - constant));
	// Calculate and verify residual
	double residual = intermediateTerm/period + constant;
	if (fabs(residual - floor(residual) - desiredValue) > tolerance) return -1;

	// If passing, derive corresponding offset.
	int64_t intermediateTermAsInt = intermediateTerm;
	// Make value non-negative, then calculate with intermediate modulo to avoid overflow
	if (intermediateTermAsInt < 0) intermediateTermAsInt += period;
	return ((intermediateTermAsInt % period) * numeratorMultiplicativeInverse) % period;
}

size_t getCoordinatesWithinTolerance(
	const NormalNoiseConfiguration *const normalNoiseConfiguration,
	const SearchConfiguration *const searchConfiguration,
	uint64_t worldseed,
	const Pos3 *const existingCoordinatesList, size_t existingCoordinatesListCapacity,
	Pos3 *const coordinates, size_t coordinatesCapacity
) {
	// TODO: Generalize for non-fixed-y noises and noises with 3+ octaves
	// TODO: Add existingCoordinatesList and existingCoordinatesListCapacity support
	(void)(existingCoordinatesList);
	(void)(existingCoordinatesListCapacity);

	PerlinNoise octaves[MAX_NORMAL_NOISE_OCTAVES];

	// Global PRNG
	Xoroshiro globalRandom, aRandom, bRandom;
	xSetSeed(&globalRandom, worldseed);
	uint64_t worldseedLo = xNextLong(&globalRandom);
	uint64_t worldseedHi = xNextLong(&globalRandom);

	// Octave A PRNG
	globalRandom.lo = worldseedLo ^ normalNoiseConfiguration->noiseHash.lo;
	globalRandom.hi = worldseedHi ^ normalNoiseConfiguration->noiseHash.hi;
	uint64_t aLo = xNextLong(&globalRandom);
	uint64_t aHi = xNextLong(&globalRandom);

	// A.0, a/b
	const OctaveConfiguration *const a0Configuration = &normalNoiseConfiguration->octaves[0];
	aRandom.lo = aLo ^ a0Configuration->hash.lo;
	aRandom.hi = aHi ^ a0Configuration->hash.hi;
	octaves[0].a = 256.*xNextDouble(&aRandom);
	double fractionalPart = octaves[0].b = 256.*xNextDouble(&aRandom);
	// Add addend and isolate fractional part
	fractionalPart += a0Configuration->y.addend;
	fractionalPart -= floor(fractionalPart);
	// FILTER 1: Check that A0.b's decimal part falls within tolerance of one of the five ideal sample values.
	size_t a0ABCBitmap = 0;
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		// Get residual; if within tolerance, add to bitmap
		double residual = fabs(fractionalPart - IDEAL_PERLIN_FRACTIONS[i]);
		if (residual > searchConfiguration->y.tolerance) continue;
		a0ABCBitmap |= UINT64_C(1) << (i + 5);
	}
	// If none passed, end
	if (likely(!a0ABCBitmap)) return 0;

	// Octave B PRNG
	uint64_t bLo = xNextLong(&globalRandom);
	uint64_t bHi = xNextLong(&globalRandom);

	// B.0, a/b
	const OctaveConfiguration *const b0Configuration = &normalNoiseConfiguration->octaves[1];
	bRandom.lo = bLo ^ b0Configuration->hash.lo;
	bRandom.hi = bHi ^ b0Configuration->hash.hi;
	octaves[1].a = 256.*xNextDouble(&bRandom);
	fractionalPart = octaves[1].b = 256.*xNextDouble(&bRandom);
	// Add addend and isolate fractional part
	fractionalPart += b0Configuration->y.addend;
	fractionalPart -= floor(fractionalPart);
	// FILTER 2: check that B0.b's decimal part falls within tolerance of one of the five ideal sample values.
	size_t b0ABCBitmap = 0;
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		// Get residual; if within tolerance, add to bitmap
		double residual = fabs(fractionalPart - IDEAL_PERLIN_FRACTIONS[i]);
		if (residual > searchConfiguration->y.tolerance) continue;
		b0ABCBitmap |= UINT64_C(1) << (i + 5);
	}
	// If none passed, end
	if (likely(!b0ABCBitmap)) return 0;
	#if DEBUG
		printf("[Passed 0b.y]\n");
	#endif

	const OctaveCardinalConfiguration *const b0ConfigurationX = &b0Configuration->x;
	// Add addend and isolate fractional part
	fractionalPart = octaves[1].a + b0ConfigurationX->addend;
	fractionalPart -= floor(fractionalPart);
	int32_t xOffsets[sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS)];
	// FILTER 3: check that B0.a's decimal part falls within tolerance of one of the five ideal sample values.
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		// Get best x-offset; if within tolerance, add to bitmap
		xOffsets[i] = getBestOffsetInPeriod(fractionalPart, IDEAL_PERLIN_FRACTIONS[i], b0ConfigurationX->period, b0ConfigurationX->numeratorInverseModPeriod, searchConfiguration->x.tolerance);
		#if DEBUG
			printf("[%f, %f -> %f, %f, %d, %d -> %d, %f]\n", octaves[1].a, b0ConfigurationX->addend, fractionalPart, IDEAL_PERLIN_FRACTIONS[i], b0ConfigurationX->period, b0ConfigurationX->numeratorInverseModPeriod, xOffsets[i], searchConfiguration->x.tolerance);
		#endif
		if (xOffsets[i] == -1) continue;
		b0ABCBitmap |= UINT64_C(1) << (i + 10);
	}
	// If none passed, end
	if (!(b0ABCBitmap & 0b111110000000000)) return 0;
	#if DEBUG
		printf("[Passed 0b.x]\n");
	#endif

	// B.0, c
	const OctaveCardinalConfiguration *const b0ConfigurationZ = &b0Configuration->z;
	fractionalPart = octaves[1].c = 256.*xNextDouble(&bRandom);
	// Add addend and isolate fractional part
	fractionalPart += b0ConfigurationZ->addend;
	fractionalPart -= floor(fractionalPart);
	int32_t zOffsets[sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS)];
	// FILTER 4: check that B0.c's decimal part falls within tolerance of one of the five ideal sample values.
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		// Get best z-offset; if within tolerance, add to bitmap
		zOffsets[i] = getBestOffsetInPeriod(fractionalPart, IDEAL_PERLIN_FRACTIONS[i], b0ConfigurationZ->period, b0ConfigurationZ->numeratorInverseModPeriod, searchConfiguration->z.tolerance);
		if (zOffsets[i] == -1) continue;
		b0ABCBitmap |= UINT64_C(1) << (i + 0);
	}
	// If none passed, end
	if (!(b0ABCBitmap & 0b000000000011111)) return 0;

	// FILTER 5: check that any B0.a+b+c cases match one of the 24 required patterns
	/* TODO: A list of matching indices may be faster than a bitmap, since it will avoid
	   needless iterations over every failed case later.*/
	size_t b0PatternBitmap = 0;
	for (size_t i = 0; i < sizeof(IDEAL_ABCS_AS_BITMAPS)/sizeof(*IDEAL_ABCS_AS_BITMAPS); ++i) {
		// If bitmap matches an ideal pattern, add to second bitmap
		if ((b0ABCBitmap & IDEAL_ABCS_AS_BITMAPS[i]) != IDEAL_ABCS_AS_BITMAPS[i]) continue;
		b0PatternBitmap |= UINT64_C(1) << i;
	}
	// If none matched, end
	if (!b0PatternBitmap) return 0;
	#if DEBUG
		printf("[Passed 0b.xyz]\n");
	#endif

	const OctaveCardinalConfiguration *const a0ConfigurationX = &a0Configuration->x;
	// Add addend and isolate fractional part
	fractionalPart = octaves[0].a + a0ConfigurationX->addend;
	fractionalPart -= floor(fractionalPart);
	// FILTER 6: check that A0.a's decimal part falls within tolerance of one of the five ideal sample values, AND the A0 x-offset is a divisor of the B0 x-offset.
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		// Get best x-offset, and ensure it's a multiple of 0b's best x-offset; if within tolerance, add to bitmap
		int32_t xOffset = getBestOffsetInPeriod(fractionalPart, IDEAL_PERLIN_FRACTIONS[i], a0ConfigurationX->period, a0ConfigurationX->numeratorInverseModPeriod, searchConfiguration->x.tolerance);
		/* TODO: This needs to check all xOffsets, and add to bitmap if it matches the period of any of them.
		   We should also remove bits in b0ABCBitmap that don't correspond to any in a0ABCBitmap. */
		#if DEBUG
			printf("[%f, %f -> %f, %f, %d, %d -> %d =? %d, %d]\n", octaves[0].a, a0ConfigurationX->addend, fractionalPart, IDEAL_PERLIN_FRACTIONS[i], a0ConfigurationX->period, a0ConfigurationX->numeratorInverseModPeriod, xOffset, xOffsets[i], xOffsets[i] % a0ConfigurationX->period);
		#endif
		if (xOffset == -1 || xOffset != xOffsets[i] % a0ConfigurationX->period) continue;
		a0ABCBitmap |= UINT64_C(1) << (i + 10);
	}
	// If none passed, end
	if (!(a0ABCBitmap & 0b111110000000000)) return 0;
	#if DEBUG
		printf("[Passed 0a.x]\n");
	#endif

	// A.0, c
	const OctaveCardinalConfiguration *const a0ConfigurationZ = &a0Configuration->z;
	fractionalPart = octaves[0].c = 256.*xNextDouble(&aRandom);
	// Add addend and isolate fractional part
	fractionalPart += a0ConfigurationZ->addend;
	fractionalPart -= floor(fractionalPart);
	// FILTER 7: check that A0.c's decimal part falls within tolerance of one of the five ideal sample values, AND the A0 z-offset is a divisor of the B0 z-offset.
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		// Get best z-offset, and ensure it's a multiple of 0b's best z-offset; if within tolerance, add to bitmap
		int32_t zOffset = getBestOffsetInPeriod(fractionalPart, IDEAL_PERLIN_FRACTIONS[i], a0ConfigurationZ->period, a0ConfigurationZ->numeratorInverseModPeriod, searchConfiguration->z.tolerance);
		/* TODO: This needs to check all zOffsets, and add to bitmap if it matches the period of any of them.
		   We should also remove bits in b0ABCBitmap that don't correspond to any in a0ABCBitmap. */
		if (zOffset == -1 || zOffset != zOffsets[i] % a0ConfigurationZ->period) continue;
		a0ABCBitmap |= UINT64_C(1) << (i + 0);
	}
	if (!(a0ABCBitmap & 0b000000000011111)) return 0;
	#if DEBUG
		printf("[Passed 0a.z]\n");
	#endif

	// FILTER 8: check that any A0.a+b+c cases match one of the 24 required patterns
	/* TODO: A list of matching indices may be faster than a bitmap, since it will avoid
	   needless iterations over every failed case later.*/
	size_t a0PatternBitmap = 0;
	for (size_t i = 0; i < sizeof(IDEAL_ABCS_AS_BITMAPS)/sizeof(*IDEAL_ABCS_AS_BITMAPS); ++i) {
		// If bitmap matches an ideal pattern, add to second bitmap
		if ((a0ABCBitmap & IDEAL_ABCS_AS_BITMAPS[i]) != IDEAL_ABCS_AS_BITMAPS[i]) continue;
		a0PatternBitmap |= UINT64_C(1) << i;
	}
	// If none matched, end
	if (!a0PatternBitmap) return 0;
	#if DEBUG
		printf("[Passed 0a.xyz]\n");
	#endif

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
	Pos3 interimScaledCoordinates[coordinatesCapacity];
	// Pos3 interimScaledCoordinates[searchConfiguration->maxPossibleCoordinates];
	size_t interimCoordinatesSize = 0;
	const TwoPartBitmap *const idealDEntries = searchConfiguration->searchForPositive ? MAX_IDEAL_D_ENTRIES : MIN_IDEAL_D_ENTRIES;
	for (size_t i = 0; i < sizeof(IDEAL_ABCS)/sizeof(*IDEAL_ABCS); ++i) {
		if (!(b0PatternBitmap & (UINT64_C(1) << i))) continue;
		Pos3 idealOffsets = IDEAL_ABCS[i];

		// If a bruteforce of all d-integers would be faster than iterating over coordinates manually:
		if (searchConfiguration->shouldReverseCoordinates) {
			// Emulate each d-integer selection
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

					/* Test if v4.a, v4.b, v5.a, v5.b, v6.a, v6.b, v7.a, v7.b match ideal d-values
					   for current ABC pattern.*/
					TwoPartBitmap dBitmap = {
						(UINT64_C(1) << ((v4.a & 15) + 48)) |
						(UINT64_C(1) << ((v4.b & 15) + 32)) |
						(UINT64_C(1) << ((v5.a & 15) + 16)) |
						(UINT64_C(1) << ((v5.b & 15) + 0)),
						(UINT64_C(1) << ((v6.a & 15) + 48)) |
						(UINT64_C(1) << ((v6.b & 15) + 32)) |
						(UINT64_C(1) << ((v7.a & 15) + 16)) |
						(UINT64_C(1) << ((v7.b & 15) + 0))
					};
					if (
						(dBitmap.first & idealDEntries[i].first) != dBitmap.first ||
						(dBitmap.second & idealDEntries[i].second) != dBitmap.second
					) continue;

					// TODO: Recover x/z coordinates with suitable offset from aInteger/cInteger values.
				}
			}
		} else {
			int32_t scaledStartingX = (int32_t)ceil((double)(searchConfiguration->x.minCoordinate - xOffsets[idealOffsets.x])/b0ConfigurationX->period)*b0ConfigurationX->period + xOffsets[idealOffsets.x];
			int32_t scaledStartingZ = (int32_t)ceil((double)(searchConfiguration->z.minCoordinate - zOffsets[idealOffsets.z])/b0ConfigurationZ->period)*b0ConfigurationZ->period + zOffsets[idealOffsets.z];
			for (int32_t x = scaledStartingX; x <= searchConfiguration->x.maxCoordinate; x += b0ConfigurationX->period) {
				uint8_t aInteger = (uint8_t)floor(b0ConfigurationX->numerator/b0ConfigurationX->period*x + b0ConfigurationX->addend + octaves[1].a);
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
				for (int32_t z = scaledStartingZ; z <= searchConfiguration->z.maxCoordinate; z += b0ConfigurationZ->period) {
					uint8_t cInteger = (uint8_t)floor(b0ConfigurationZ->numerator/b0ConfigurationZ->period*z + b0ConfigurationZ->addend + octaves[1].c);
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
					/* Test if v4.a, v4.b, v5.a, v5.b, v6.a, v6.b, v7.a, v7.b match d-values
					   for current ABC pattern. */
					TwoPartBitmap dBitmap = {
						(UINT64_C(1) << ((v4.a & 15) + 48)) |
						(UINT64_C(1) << ((v4.b & 15) + 32)) |
						(UINT64_C(1) << ((v5.a & 15) + 16)) |
						(UINT64_C(1) << ((v5.b & 15) + 0)),
						(UINT64_C(1) << ((v6.a & 15) + 48)) |
						(UINT64_C(1) << ((v6.b & 15) + 32)) |
						(UINT64_C(1) << ((v7.a & 15) + 16)) |
						(UINT64_C(1) << ((v7.b & 15) + 0))
					};
					if (
						(dBitmap.first & idealDEntries[i].first) != dBitmap.first ||
						(dBitmap.second & idealDEntries[i].second) != dBitmap.second
					) continue;

					if (interimCoordinatesSize >= coordinatesCapacity) goto L_stop_B0_coordinates_early;
					// if (interimCoordinatesSize >= searchConfiguration->maxPossibleCoordinates) goto L_stop_B0_coordinates_early;
					interimScaledCoordinates[interimCoordinatesSize++] = (Pos3){x, 0,z};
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
		Pos3 scaledCoordinate = interimScaledCoordinates[j];

		uint8_t aInteger = (uint8_t)floor(a0ConfigurationX->numerator/a0ConfigurationX->period*scaledCoordinate.x + a0ConfigurationX->addend + octaves[0].a);
		uint8_t cInteger = (uint8_t)floor(a0ConfigurationZ->numerator/a0ConfigurationZ->period*scaledCoordinate.z + a0ConfigurationZ->addend + octaves[0].c);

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
		/* Test if v4.a, v4.b, v5.a, v5.b, v6.a, v6.b, v7.a, v7.b match d-values
		   for current ABC pattern. */
		TwoPartBitmap dBitmap = {
			(UINT64_C(1) << ((v4.a & 15) + 48)) |
			(UINT64_C(1) << ((v4.b & 15) + 32)) |
			(UINT64_C(1) << ((v5.a & 15) + 16)) |
			(UINT64_C(1) << ((v5.b & 15) + 0)),
			(UINT64_C(1) << ((v6.a & 15) + 48)) |
			(UINT64_C(1) << ((v6.b & 15) + 32)) |
			(UINT64_C(1) << ((v7.a & 15) + 16)) |
			(UINT64_C(1) << ((v7.b & 15) + 0))
		};
		/* WARNING: I am 99% sure this is unsound.
		   TODO: We need to instead create "chains" of 0bs+matching 0as+matching 1bs+ we then check.*/
		for (size_t i = 0; i < sizeof(IDEAL_ABCS)/sizeof(*IDEAL_ABCS); ++i) {
			if (
				!(a0PatternBitmap & (UINT64_C(1) << i)) ||
				(dBitmap.first & idealDEntries[i].first) != dBitmap.first ||
				(dBitmap.second & idealDEntries[i].second) != dBitmap.second
			) continue;

			if (coordinatesSize >= coordinatesCapacity) goto L_stop_A0_coordinates_early;
			// if (coordinatesSize >= searchConfiguration->maxPossibleCoordinates) goto L_stop_A0_coordinates_early;
			// Scale coordinates back to original scale
			coordinates[coordinatesSize++] = (Pos3){
				scaledCoordinate.x*normalNoiseConfiguration->xScale,
				0,
				scaledCoordinate.z*normalNoiseConfiguration->zScale
			};
		}
	}
	L_stop_A0_coordinates_early: ;

	// Return coordinates
	return coordinatesSize;
}