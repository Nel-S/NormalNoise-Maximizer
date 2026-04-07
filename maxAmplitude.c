#include "maxAmplitude.h"
#include "normalNoises.h"

size_t getCoordinatesWithinTolerance(
	const NormalNoiseConfiguration *const normalNoiseConfiguration,
	const SearchConfiguration *const searchConfiguration,
	uint64_t worldseed,
	const Pos *const existingCoordinatesList, size_t existingCoordinatesListCapacity,
	Pos *const coordinates
) {
	// TODO: Generalize for non-fixed-y noises and noises with 3+ octaves
	// TODO: Add existingCoordinatesList and existingCoordinatesListCapacity support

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
		double residual = fabs(fractionalPart - IDEAL_PERLIN_FRACTIONS[i]);
		if (residual > searchConfiguration->y.tolerance) continue;
		// If passing, add to bitmap
		a0ABCBitmap |= UINT64_C(1) << (i + 5);
	}
	// If none pass, end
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
		double residual = fabs(fractionalPart - IDEAL_PERLIN_FRACTIONS[i]);
		if (residual > searchConfiguration->y.tolerance) continue;
		// If passing, add to bitmap
		b0ABCBitmap |= UINT64_C(1) << (i + 5);
	}
	// If none pass, end
	if (likely(!b0ABCBitmap)) return 0;

	const OctaveCardinalConfiguration *const b0ConfigurationX = &b0Configuration->x;
	// Add addend and isolate fractional part
	fractionalPart = octaves[1].a + b0ConfigurationX->addend;
	fractionalPart -= floor(fractionalPart);
	int32_t xOffsets[sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS)];
	// FILTER 3: check that B0.a's decimal part falls within tolerance of one of the five ideal sample values.
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		int32_t xOffset = xOffsets[i] = getOptimalSamplingMultiple(fractionalPart, IDEAL_PERLIN_FRACTIONS[i], b0ConfigurationX->period, b0ConfigurationX->numeratorInverseModPeriod);
		double residual = fabs(fractionalPart + b0ConfigurationX->numerator/b0ConfigurationX->period*xOffset - IDEAL_PERLIN_FRACTIONS[i]);
		if (residual > searchConfiguration->x.tolerance) continue;
		b0ABCBitmap |= UINT64_C(1) << (i + 10);
	}
	if (!(b0ABCBitmap & 0b111110000000000)) return 0;

	// B.0, c
	const OctaveCardinalConfiguration *const b0ConfigurationZ = &b0Configuration->z;
	fractionalPart = octaves[1].c = 256.*xNextDouble(&bRandom);
	// Add addend and isolate fractional part
	fractionalPart += b0ConfigurationZ->addend;
	fractionalPart -= floor(fractionalPart);
	int32_t zOffsets[sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS)];
	// FILTER 4: check that B0.c's decimal part falls within tolerance of one of the five ideal sample values.
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		int32_t zOffset = zOffsets[i] = getOptimalSamplingMultiple(fractionalPart, IDEAL_PERLIN_FRACTIONS[i], b0ConfigurationZ->period, b0ConfigurationZ->numeratorInverseModPeriod);
		double residual = fabs(fractionalPart + b0ConfigurationZ->numerator/b0ConfigurationZ->period*zOffset - IDEAL_PERLIN_FRACTIONS[i]);
		if (residual > searchConfiguration->z.tolerance) continue;
		b0ABCBitmap |= UINT64_C(1) << (i + 0);
	}
	if (!(b0ABCBitmap & 0b000000000011111)) return 0;

	// FILTER 5: check that any B0.a+b+c cases match one of the 24 required patterns
	size_t b0PatternBitmap = 0;
	for (size_t i = 0; i < sizeof(IDEAL_ABCS_AS_BITMAPS)/sizeof(*IDEAL_ABCS_AS_BITMAPS); ++i) {
		if ((b0ABCBitmap & IDEAL_ABCS_AS_BITMAPS[i]) != IDEAL_ABCS_AS_BITMAPS[i]) continue;
		b0PatternBitmap |= UINT64_C(1) << i;
	}
	if (!b0PatternBitmap) return 0;

	const OctaveCardinalConfiguration *const a0ConfigurationX = &a0Configuration->x;
	// Add addend and isolate fractional part
	fractionalPart = octaves[0].a + a0ConfigurationX->addend;
	fractionalPart -= floor(fractionalPart);
	// FILTER 6: check that A0.a's decimal part falls within tolerance of one of the five ideal sample values, AND the A0 x-offset is a divisor of the B0 x-offset.
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		int32_t xOffset = getOptimalSamplingMultiple(fractionalPart, IDEAL_PERLIN_FRACTIONS[i], a0ConfigurationX->period, a0ConfigurationX->numeratorInverseModPeriod);
		if (xOffset != xOffsets[i] % a0ConfigurationX->period) continue;
		double residual = fabs(fractionalPart + a0ConfigurationX->numerator/a0ConfigurationX->period*xOffset - IDEAL_PERLIN_FRACTIONS[i]);
		if (residual > searchConfiguration->x.tolerance) continue;
		a0ABCBitmap |= UINT64_C(1) << (i + 10);
	}
	if (!(a0ABCBitmap & 0b111110000000000)) return 0;

	// A.0, c
	const OctaveCardinalConfiguration *const a0ConfigurationZ = &a0Configuration->z;
	fractionalPart = octaves[0].c = 256.*xNextDouble(&aRandom);
	// Add addend and isolate fractional part
	fractionalPart += a0ConfigurationZ->addend;
	fractionalPart -= floor(fractionalPart);
	// FILTER 7: check that A0.c's decimal part falls within tolerance of one of the five ideal sample values, AND the A0 z-offset is a divisor of the B0 z-offset.
	for (size_t i = 0; i < sizeof(IDEAL_PERLIN_FRACTIONS)/sizeof(*IDEAL_PERLIN_FRACTIONS); ++i) {
		int32_t zOffset = getOptimalSamplingMultiple(fractionalPart, IDEAL_PERLIN_FRACTIONS[i], a0ConfigurationZ->period, a0ConfigurationZ->numeratorInverseModPeriod);
		if (zOffset != zOffsets[i] % a0ConfigurationZ->period) continue;
		double residual = fabs(fractionalPart + a0ConfigurationZ->numerator/a0ConfigurationZ->period*zOffset - IDEAL_PERLIN_FRACTIONS[i]);
		if (residual > searchConfiguration->z.tolerance) continue;
		a0ABCBitmap |= UINT64_C(1) << (i + 0);
	}
	if (!(a0ABCBitmap & 0b000000000011111)) return 0;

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
	Pos interimCoordinates[searchConfiguration->maxPossibleCoordinates];
	size_t interimCoordinatesSize = 0;
	for (size_t i = 0; i < sizeof(IDEAL_ABCS)/sizeof(*IDEAL_ABCS); ++i) {
		if (!(b0PatternBitmap & (UINT64_C(1) << i))) continue;
		Pos3 idealOffsets = IDEAL_ABCS[i];

		if (searchConfiguration->shouldReverseCoordinates) {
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
			int32_t startingX = (int32_t)ceil((double)(-searchConfiguration->x.minCoordinate - xOffsets[idealOffsets.x])/b0ConfigurationX->period)*b0ConfigurationX->period + xOffsets[idealOffsets.x];
			int32_t startingZ = (int32_t)ceil((double)(-searchConfiguration->z.minCoordinate - zOffsets[idealOffsets.z])/b0ConfigurationZ->period)*b0ConfigurationZ->period + zOffsets[idealOffsets.z];
			for (int32_t x = startingX; x < searchConfiguration->x.maxCoordinate; x += b0ConfigurationX->period) {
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
				for (int32_t z = startingZ; z < searchConfiguration->z.maxCoordinate; z += b0ConfigurationZ->period) {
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
					// TODO: Test if v4.a, v4.b, v5.a, v5.b, v6.a, v6.b, v7.a, v7.b match d-values
					// for current ABC pattern. If not, continue.

					// if (interimCoordinatesSize >= MAX_COORDINATES) goto L_stop_B0_coordinates_early;
					if (interimCoordinatesSize >= searchConfiguration->maxPossibleCoordinates) goto L_stop_B0_coordinates_early;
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

		uint8_t aInteger = (uint8_t)floor(a0ConfigurationX->numerator/a0ConfigurationX->period*coordinate.x + a0ConfigurationX->addend + octaves[0].a);
		uint8_t cInteger = (uint8_t)floor(a0ConfigurationZ->numerator/a0ConfigurationZ->period*coordinate.z + a0ConfigurationZ->addend + octaves[0].c);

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

		// if (coordinatesSize >= MAX_COORDINATES) goto L_stop_A0_coordinates_early;
		if (coordinatesSize >= searchConfiguration->maxPossibleCoordinates) goto L_stop_A0_coordinates_early;
		coordinates[coordinatesSize++] = (Pos){coordinate.x, coordinate.z};
	}
	L_stop_A0_coordinates_early: ;

	// Return coordinates
	return coordinatesSize;
}