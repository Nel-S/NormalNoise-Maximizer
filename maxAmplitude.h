#ifndef MAXAMPLITUDE_H
#define MAXAMPLITUDE_H

#include "normalNoises.h"
#include "cubiomes/finders.h"

STRUCT(Position) {
	double px, pz;
};

// From Cubiomes
STRUCT(vec2) {
	uint8_t a, b;
};

// static const double PERLIN_AMPLITUDE = 1.0363538112118025;
static const double IDEAL_PERLIN_FRACTIONS[] = {
		0.35525670647621155,
		0.48149221390485764,
		0.5,
		0.5185077860951424,
		0.6447433084249496
	};

enum {_35, _48, _50, _51, _64};
static const Pos3 IDEAL_ABCS[] = {
	{_50, _48, _35},
	{_51, _50, _35},
	{_48, _50, _35},
	{_50, _51, _35},
	{_50, _64, _48},
	{_64, _50, _48},
	{_51, _64, _50},
	{_64, _51, _50},
	{_50, _35, _48},
	{_51, _35, _50},
	{_48, _35, _50},
	{_50, _48, _64},
	{_50, _35, _51},
	{_64, _48, _50},
	{_51, _50, _64},
	{_64, _50, _51},
	{_48, _64, _50},
	{_35, _50, _48},
	{_35, _51, _50},
	{_35, _48, _50},
	{_48, _50, _64},
	{_35, _50, _51},
	{_50, _51, _64},
	{_50, _64, _51},
};
static const uint32_t IDEAL_ABCS_AS_BITMAPS[] = {
	// A                        B                          C
	(UINT32_C(1) << (_50+10)) | (UINT32_C(1) << (_48+5)) | (UINT32_C(1) << (_35+0)),
	(UINT32_C(1) << (_51+10)) | (UINT32_C(1) << (_50+5)) | (UINT32_C(1) << (_35+0)),
	(UINT32_C(1) << (_48+10)) | (UINT32_C(1) << (_50+5)) | (UINT32_C(1) << (_35+0)),
	(UINT32_C(1) << (_50+10)) | (UINT32_C(1) << (_51+5)) | (UINT32_C(1) << (_35+0)),
	(UINT32_C(1) << (_50+10)) | (UINT32_C(1) << (_64+5)) | (UINT32_C(1) << (_48+0)),
	(UINT32_C(1) << (_64+10)) | (UINT32_C(1) << (_50+5)) | (UINT32_C(1) << (_48+0)),
	(UINT32_C(1) << (_51+10)) | (UINT32_C(1) << (_64+5)) | (UINT32_C(1) << (_50+0)),
	(UINT32_C(1) << (_64+10)) | (UINT32_C(1) << (_51+5)) | (UINT32_C(1) << (_50+0)),
	(UINT32_C(1) << (_50+10)) | (UINT32_C(1) << (_35+5)) | (UINT32_C(1) << (_48+0)),
	(UINT32_C(1) << (_51+10)) | (UINT32_C(1) << (_35+5)) | (UINT32_C(1) << (_50+0)),
	(UINT32_C(1) << (_48+10)) | (UINT32_C(1) << (_35+5)) | (UINT32_C(1) << (_50+0)),
	(UINT32_C(1) << (_50+10)) | (UINT32_C(1) << (_48+5)) | (UINT32_C(1) << (_64+0)),
	(UINT32_C(1) << (_50+10)) | (UINT32_C(1) << (_35+5)) | (UINT32_C(1) << (_51+0)),
	(UINT32_C(1) << (_64+10)) | (UINT32_C(1) << (_48+5)) | (UINT32_C(1) << (_50+0)),
	(UINT32_C(1) << (_51+10)) | (UINT32_C(1) << (_50+5)) | (UINT32_C(1) << (_64+0)),
	(UINT32_C(1) << (_64+10)) | (UINT32_C(1) << (_50+5)) | (UINT32_C(1) << (_51+0)),
	(UINT32_C(1) << (_48+10)) | (UINT32_C(1) << (_64+5)) | (UINT32_C(1) << (_50+0)),
	(UINT32_C(1) << (_35+10)) | (UINT32_C(1) << (_50+5)) | (UINT32_C(1) << (_48+0)),
	(UINT32_C(1) << (_35+10)) | (UINT32_C(1) << (_51+5)) | (UINT32_C(1) << (_50+0)),
	(UINT32_C(1) << (_35+10)) | (UINT32_C(1) << (_48+5)) | (UINT32_C(1) << (_50+0)),
	(UINT32_C(1) << (_48+10)) | (UINT32_C(1) << (_50+5)) | (UINT32_C(1) << (_64+0)),
	(UINT32_C(1) << (_35+10)) | (UINT32_C(1) << (_50+5)) | (UINT32_C(1) << (_51+0)),
	(UINT32_C(1) << (_50+10)) | (UINT32_C(1) << (_51+5)) | (UINT32_C(1) << (_64+0)),
	(UINT32_C(1) << (_50+10)) | (UINT32_C(1) << (_64+5)) | (UINT32_C(1) << (_51+0)),
};
static const uint16_t IDEAL_D_ENTRIES[] = {
	(UINT16_C(1) << 0) | (UINT16_C(1) << 1) | (UINT16_C(1) << 2) | (UINT16_C(1) << 3) |
			(UINT16_C(1) << 6) | (UINT16_C(1) << 7) | (UINT16_C(1) << 11) | (UINT16_C(1) << 11),
};

static inline size_t getMaxAxisIterations(int32_t halfLength, int32_t period) {
	return (size_t)(
		(int64_t)floor(((double)halfLength - 1.)/(double)period) - (int64_t)ceil((double)-halfLength/(double)period) + 1
	);
}

// Finds the optimal sampling index `x` in [0, period - 1] such that constant + (numerator/period)*x ~ desiredValue (modulo 1).
static inline int32_t getOptimalSamplingMultiple(double constant, double desiredValue, int32_t period, int32_t numeratorMultiplicativeInverse) {
	return (numeratorMultiplicativeInverse * (int32_t)round(period*(desiredValue - constant))) % period;
}

/*
	Fills `coordinates` with which coordinates--if any--correspond to a NormalNoise sample,
	on the provided worldseed, with fractional portions within the provided tolerance
	of the best possible values.
	The tolerance must be in the range [0, 1].
	Returns the number of coordinates filled.
*/
size_t getCoordinatesWithinTolerance(const NormalNoiseConfiguration *const configuration, uint64_t worldseed, double tolerance, Pos *const existingCoordinatesList, size_t existingCoordinatesListCapacity, Pos *const coordinates, size_t coordinatesCapacity);

#endif