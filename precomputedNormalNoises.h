#ifndef PRECOMPUTEDNORMALNOISES_H_
#define PRECOMPUTEDNORMALNOISES_H_

#include "normalNoises.h"

/* NOTE: Temperature, Vegetation, Continentalness, Erosion, and Ridge are sampled
on a 1:4-block scale, not a 1:1 scale. Therefore on a block level, their periods, etc.
will be 4 times larger.
*/
static const NormalNoiseConfiguration TEMPERATURE_CONFIGURATION = {
    {
        // A.0
        {
            1.,
            1,
            1024,
            OCTAVE_HASHES[10],
        },
        // B.0
        {
            337.,
            230321,
            338944,
            OCTAVE_HASHES[10],
        },
        // A.1
        {
            1.,
            1,
            256,
            OCTAVE_HASHES[8],
        },
        // B.1
        {
            337.,
            60849,
            84736,
            OCTAVE_HASHES[8],
        },
    },
    4,
    // MD5 "minecraft:temperature"
    {0x5c7e6b29735f0d7f, 0xf7d86f1bbc734988},
    true
};

static const NormalNoiseConfiguration VEGETATION_CONFIGURATION = {
	{
		// A.0
		{
			1.,
			1,
			256,
			OCTAVE_HASHES[8],
		},
		// B.0
		{
			337.,
			60849,
			84736,
			OCTAVE_HASHES[8],
		},
		// A.1
		{
			1.,
			1,
			128,
			OCTAVE_HASHES[7],
		},
		// B.1
		{
			337.,
			18481,
			42368,
			OCTAVE_HASHES[7],
		},
	},
	4,
	// MD5 "minecraft:vegetation"
	{0x81bb4d22e8dc168e, 0xf1c8b4bea16303cd},
	true
};

static const NormalNoiseConfiguration CONTINENTALNESS_CONFIGURATION = {
	{
		// A.0
		{
			1.,
			1,
			512,
			OCTAVE_HASHES[9],
		},
		// B.0
		{
			337.,
			60849,
			169472,
			OCTAVE_HASHES[9],
		},
		// A.1
		{
			1.,
			1,
			256,
			OCTAVE_HASHES[8],
		},
		// B.1
		{
			337.,
			60849,
			84736,
			OCTAVE_HASHES[8],
		},
		// A.2
		{
			1.,
			1,
			128,
			OCTAVE_HASHES[7],
		},
		// B.2
		{
			337.,
			18481,
			42368,
			OCTAVE_HASHES[7],
		},
		// A.3
		{
			1.,
			1,
			64,
			OCTAVE_HASHES[6],
		},
		// B.3
		{
			337.,
			18481,
			21184,
			OCTAVE_HASHES[6],
		},
		// A.4
		{
			1.,
			1,
			32,
			OCTAVE_HASHES[5],
		},
		// B.4
		{
			337.,
			7889,
			10592,
			OCTAVE_HASHES[5],
		},
		// A.5
		{
			1.,
			1,
			16,
			OCTAVE_HASHES[4],
		},
		// B.5
		{
			337.,
			2593,
			5296,
			OCTAVE_HASHES[4],
		},
		// A.6
		{
			1.,
			1,
			8,
			OCTAVE_HASHES[3],
		},
		// B.6
		{
			337.,
			2593,
			2648,
			OCTAVE_HASHES[3],
		},
		// A.7
		{
			1.,
			1,
			4,
			OCTAVE_HASHES[2],
		},
		// B.7
		{
			337.,
			1269,
			1324,
			OCTAVE_HASHES[2],
		},
		// A.8
		{
			1.,
			1,
			2,
			OCTAVE_HASHES[1],
		},
		// B.8
		{
			337.,
			607,
			662,
			OCTAVE_HASHES[1],
		},
	},
	18,
	// MD5 "minecraft:continentalness"
	{0x83886c9d0ae3a662, 0xafa638a61b42e8ad},
	true
};

static const NormalNoiseConfiguration EROSION_CONFIGURATION = {
	{
		// A.0
		{
			1.,
			1,
			512,
			OCTAVE_HASHES[9],
		},
		// B.0
		{
			337.,
			60849,
			169472,
			OCTAVE_HASHES[9],
		},
		// A.1
		{
			1.,
			1,
			256,
			OCTAVE_HASHES[8],
		},
		// B.1
		{
			337.,
			60849,
			84736,
			OCTAVE_HASHES[8],
		},
		// A.2
		{
			1.,
			1,
			64,
			OCTAVE_HASHES[6],
		},
		// B.2
		{
			337.,
			18481,
			21184,
			OCTAVE_HASHES[6],
		},
		// A.3
		{
			1.,
			1,
			32,
			OCTAVE_HASHES[5],
		},
		// B.3
		{
			337.,
			7889,
			10592,
			OCTAVE_HASHES[5],
		},
	},
	8,
	// MD5 "minecraft:erosion"
	{0xd02491e6058f6fd8, 0x4792512c94c17a80},
	true
};

static const NormalNoiseConfiguration TEMPERATURE_LARGE_CONFIGURATION = {
	{
		// A.0
		{
			1.,
			1,
			4096,
			OCTAVE_HASHES[12],
		},
		// B.0
		{
			337.,
			1247153,
			1355776,
			OCTAVE_HASHES[12],
		},
		// A.1
		{
			1.,
			1,
			1024,
			OCTAVE_HASHES[10],
		},
		// B.1
		{
			337.,
			230321,
			338944,
			OCTAVE_HASHES[10],
		},
	},
	4,
	// MD5 "minecraft:temperature_large"
	{0x944b0073edf549db, 0x4ff44347e9d22b96},
	true
};

static const NormalNoiseConfiguration VEGETATION_LARGE_CONFIGURATION = {
	{
		// A.0
		{
			1.,
			1,
			1024,
			OCTAVE_HASHES[10],
		},
		// B.0
		{
			337.,
			230321,
			338944,
			OCTAVE_HASHES[10],
		},
		// A.1
		{
			1.,
			1,
			512,
			OCTAVE_HASHES[9],
		},
		// B.1
		{
			337.,
			60849,
			169472,
			OCTAVE_HASHES[9],
		},
	},
	4,
	// MD5 "minecraft:vegetation_large"
	{0x71b8ab943dbd5301, 0xbb63ddcf39ff7a2b},
	true
};

static const NormalNoiseConfiguration CONTINENTALNESS_LARGE_CONFIGURATION = {
	{
		// A.0
		{
			1.,
			1,
			2048,
			OCTAVE_HASHES[11],
		},
		// B.0
		{
			337.,
			569265,
			677888,
			OCTAVE_HASHES[11],
		},
		// A.1
		{
			1.,
			1,
			1024,
			OCTAVE_HASHES[10],
		},
		// B.1
		{
			337.,
			230321,
			338944,
			OCTAVE_HASHES[10],
		},
		// A.2
		{
			1.,
			1,
			512,
			OCTAVE_HASHES[9],
		},
		// B.2
		{
			337.,
			60849,
			169472,
			OCTAVE_HASHES[9],
		},
		// A.3
		{
			1.,
			1,
			256,
			OCTAVE_HASHES[8],
		},
		// B.3
		{
			337.,
			60849,
			84736,
			OCTAVE_HASHES[8],
		},
		// A.4
		{
			1.,
			1,
			128,
			OCTAVE_HASHES[7],
		},
		// B.4
		{
			337.,
			18481,
			42368,
			OCTAVE_HASHES[7],
		},
		// A.5
		{
			1.,
			1,
			64,
			OCTAVE_HASHES[6],
		},
		// B.5
		{
			337.,
			18481,
			21184,
			OCTAVE_HASHES[6],
		},
		// A.6
		{
			1.,
			1,
			32,
			OCTAVE_HASHES[5],
		},
		// B.6
		{
			337.,
			7889,
			10592,
			OCTAVE_HASHES[5],
		},
		// A.7
		{
			1.,
			1,
			16,
			OCTAVE_HASHES[4],
		},
		// B.7
		{
			337.,
			2593,
			5296,
			OCTAVE_HASHES[4],
		},
		// A.8
		{
			1.,
			1,
			8,
			OCTAVE_HASHES[3],
		},
		// B.8
		{
			337.,
			2593,
			2648,
			OCTAVE_HASHES[3],
		},
	},
	18,
	// MD5 "minecraft:continentalness_large"
	{0x9a3f51a113fce8dc, 0xee2dbd157e5dcdad},
	true
};

static const NormalNoiseConfiguration EROSION_LARGE_CONFIGURATION = {
	{
		// A.0
		{
			1.,
			1,
			2048,
			OCTAVE_HASHES[11],
		},
		// B.0
		{
			337.,
			569265,
			677888,
			OCTAVE_HASHES[11],
		},
		// A.1
		{
			1.,
			1,
			1024,
			OCTAVE_HASHES[10],
		},
		// B.1
		{
			337.,
			230321,
			338944,
			OCTAVE_HASHES[10],
		},
		// A.2
		{
			1.,
			1,
			256,
			OCTAVE_HASHES[8],
		},
		// B.2
		{
			337.,
			60849,
			84736,
			OCTAVE_HASHES[8],
		},
		// A.3
		{
			1.,
			1,
			128,
			OCTAVE_HASHES[7],
		},
		// B.3
		{
			337.,
			18481,
			42368,
			OCTAVE_HASHES[7],
		},
	},
	8,
	// MD5 "minecraft:erosion_large"
	{0x8c984b1f8702a951, 0xead7b1f92bae535f},
	true
};

static const NormalNoiseConfiguration RIDGE_CONFIGURATION = {
	{
		// A.0
		{
			1.,
			1,
			128,
			OCTAVE_HASHES[7],
		},
		// B.0
		{
			337.,
			18481,
			42368,
			OCTAVE_HASHES[7],
		},
		// A.1
		{
			1.,
			1,
			64,
			OCTAVE_HASHES[6],
		},
		// B.1
		{
			337.,
			18481,
			21184,
			OCTAVE_HASHES[6],
		},
		// A.2
		{
			1.,
			1,
			32,
			OCTAVE_HASHES[5],
		},
		// B.2
		{
			337.,
			7889,
			10592,
			OCTAVE_HASHES[5],
		},
	},
	6,
	// MD5 "minecraft:ridge"
	{0xefc8ef4d36102b34, 0x1beeeb324a0f24ea},
	true
};

static const NormalNoiseConfiguration ICEBERG_PILLAR_ROOF_CONFIGURATION = {
    {
        // A.0
        {
            117.,
            253,
            8*100,
            OCTAVE_HASHES[3],
        },
        // B.0
        {
            117.*337.,
            251469,
            8*100*331,
            OCTAVE_HASHES[3],
        },
    },
    2,
    // MD5 "minecraft:iceberg_pillar_roof"
    {0x5d2cecc3b9766e21, 0xf3329a2dbadd7627},
    true
};

#endif

