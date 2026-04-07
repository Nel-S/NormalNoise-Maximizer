#ifndef PRECOMPUTEDCONFIGURATIONS_H_
#define PRECOMPUTEDCONFIGURATIONS_H_

#include "normalNoises.h"

/* =========================================
    PRECOMPUTED NORMAL NOISE CONFIGURATIONS
   ========================================= */

static const NormalNoiseConfiguration TEMPERATURE_CONFIGURATION = {
	{
		// 0.A
		{
			{1., 1, 0., 1024}, // x
			{0., 0, 0., 1}, // y
			{1., 1, 0., 1024}, // z
			OCTAVE_HASHES[10],
		},
		// 0.B
		{
			{337., 230321, 0., 338944}, // x
			{0., 0, 0., 1}, // y
			{337., 230321, 0., 338944}, // z
			OCTAVE_HASHES[10],
		},
		// 1.A
		{
			{1., 1, 0., 256}, // x
			{0., 0, 0., 1}, // y
			{1., 1, 0., 256}, // z
			OCTAVE_HASHES[8],
		},
		// 1.B
		{
			{337., 60849, 0., 84736}, // x
			{0., 0, 0., 1}, // y
			{337., 60849, 0., 84736}, // z
			OCTAVE_HASHES[8],
		},
	},
	4, 4, 0, 4,
	// MD5 "minecraft:temperature"
	{0x5c7e6b29735f0d7f, 0xf7d86f1bbc734988},
};

static const NormalNoiseConfiguration TEMPERATURE_LARGE_CONFIGURATION = {
	{
		// 0.A
		{
			{1., 1, 0., 4096}, // x
			{0., 0, 0., 1}, // y
			{1., 1, 0., 4096}, // z
			OCTAVE_HASHES[12],
		},
		// 0.B
		{
			{337., 1247153, 0., 1355776}, // x
			{0., 0, 0., 1}, // y
			{337., 1247153, 0., 1355776}, // z
			OCTAVE_HASHES[12],
		},
		// 1.A
		{
			{1., 1, 0., 1024}, // x
			{0., 0, 0., 1}, // y
			{1., 1, 0., 1024}, // z
			OCTAVE_HASHES[10],
		},
		// 1.B
		{
			{337., 230321, 0., 338944}, // x
			{0., 0, 0., 1}, // y
			{337., 230321, 0., 338944}, // z
			OCTAVE_HASHES[10],
		},
	},
	4, 4, 0, 4,
	// MD5 "minecraft:temperature_large"
	{0x944b0073edf549db, 0x4ff44347e9d22b96},
};

static const NormalNoiseConfiguration ICEBERG_PILLAR_ROOF_CONFIGURATION = {
	{
		// 0.A
		{
			{117., 253, 0., 800}, // x
			{0., 0, 0., 1}, // y
			{117., 253, 0., 800}, // z
			OCTAVE_HASHES[3],
		},
		// 0.B
		{
			{39429., 251469, 0., 264800}, // x
			{0., 0, 0., 1}, // y
			{39429., 251469, 0., 264800}, // z
			OCTAVE_HASHES[3],
		},
	},
	2, 1, 0, 1,
	// MD5 "minecraft:iceberg_pillar_roof"
	{0x5d2cecc3b9766e21, 0xf3329a2dbadd7627},
};



/* ===================================
    PRECOMPUTED SEARCH CONFIGURATIONS
   =================================== */

static const SearchConfiguration TALLEST_ICEBERG_SEARCH_CONFIGURATION = {
	{-30000000, 29999999, 0.0438}, // x
	{-30000000, 29999999, 0.0438}, // y
	{-30000000, 29999999, 0.0438}, // z
	true,
	29680704 /* [Overestimate] */, true, /* [Might not be the case] */
};

#endif

