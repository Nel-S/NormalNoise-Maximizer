#include "./core/bruteforce.h"
#include "../precomputedNormalNoises.h"
#include "../maxAmplitude.h"
#include <stdio.h>

const uint64_t GLOBAL_START_INTEGER = 0;
const uint64_t GLOBAL_NUMBER_OF_INTEGERS = CHECK_THIS_INTEGER_AND_FOLLOWING(GLOBAL_START_INTEGER, 63);
const int GLOBAL_NUMBER_OF_WORKERS = 4;
const char *INPUT_FILEPATH = NULL;
const char *OUTPUT_FILEPATH = NULL;
const bool TIME_PROGRAM = false;

const size_t MAX_COORDINATES = 51529; // maxAxisIterations(WORLD_HALF_LENGTH, NormalNoiseConfiguration.octaves[1].period)**2
// static const double ROOF_ABC_TOLERANCE = 0.02;
static const double ROOF_ABC_TOLERANCE = 1.;

#define MIN(X, Y) ((X) < (Y) ? (X) : (Y))
const size_t SEA_LEVEL = 63;

volatile int32_t currentBestHeight = 0;

void *runWorker(void *workerIndex) {
	DoublePerlinNoise surface, pillar;
	PerlinNoise surfaceOctaves[6], pillarOctaves[8];
	Xoroshiro globalRandom;
	BiomeNoise biomeNoise;

	SearchConfiguration searchConfiguration;
	if (!initializeSearchConfiguration(
		&searchConfiguration,
		&ICEBERG_PILLAR_ROOF_CONFIGURATION,
		true,
		-WORLD_HALF_LENGTH, WORLD_HALF_LENGTH - 1,
		-64, 319,
		-WORLD_HALF_LENGTH, WORLD_HALF_LENGTH - 1,
		0.
	)) return NULL;

	Pos coordinates[MAX_COORDINATES];

	uint64_t worldseed;
	if (!getNextInteger(&workerIndex, &worldseed)) return NULL;
	do {
		// Pillar roof
		size_t coordinatesSize = getCoordinatesWithinTolerance(
			&ICEBERG_PILLAR_ROOF_CONFIGURATION,
			&searchConfiguration,
			worldseed,
			NULL, 0,
			coordinates, MAX_COORDINATES
		);
		if (likely(!coordinatesSize)) continue;

		xSetSeed(&globalRandom, worldseed);
    	uint64_t worldseedLo = xNextLong(&globalRandom);
    	uint64_t worldseedHi = xNextLong(&globalRandom);

		// Iceberg Surface
		static const double ICEBERG_SURFACE_AMPLITUDES[] = {1., 1., 1.};
		globalRandom.lo = worldseedLo ^ 0xbbdbd5072e18adc7;
		globalRandom.hi = worldseedHi ^ 0x790832084121615d;
		xDoublePerlinInit(&surface, &globalRandom, surfaceOctaves, ICEBERG_SURFACE_AMPLITUDES, -6, sizeof(ICEBERG_SURFACE_AMPLITUDES)/sizeof(*ICEBERG_SURFACE_AMPLITUDES), -1);

		//Iceberg Pillar
		static const double ICEBERG_PILLAR_AMPLITUDES[] = {1., 1., 1., 1.};
		globalRandom.lo = worldseedLo ^ 0xd27f48cf79b78ad1;
		globalRandom.hi = worldseedHi ^ 0x7fe27bff85dadd65;
		xDoublePerlinInit(&pillar, &globalRandom, pillarOctaves, ICEBERG_PILLAR_AMPLITUDES, -6, sizeof(ICEBERG_PILLAR_AMPLITUDES)/sizeof(*ICEBERG_PILLAR_AMPLITUDES), -1);

		for (size_t i = 0; i < coordinatesSize; ++i) {
			Pos *const coordinate = &coordinates[i];
			double surfaceSample = 8.25*fabs(sampleDoublePerlin(&surface, coordinate->x, 0., coordinate->z));
			int32_t surfaceSampleHeight = surfaceSample * surfaceSample * 1.2;
			if (surfaceSampleHeight + SEA_LEVEL - 1 <= currentBestHeight || surfaceSample <= 1.8) continue;
			// printf("%f\t... = %d\n", surfaceSampleA0, surfaceSampleHeight + SEA_LEVEL - 1);

			double pillarSample = 15.*sampleDoublePerlin(&pillar, coordinate->x*1.28, 0., coordinate->z*1.28);
			int32_t pillarSampleHeight = pillarSample * pillarSample * 1.2;
			if (pillarSampleHeight + SEA_LEVEL - 1 <= currentBestHeight || pillarSample <= 1.8) continue;
			// printf("%" PRId32 "\t%f\t%f\n", roofSampleHeight, surfaceSample, pillarSample);

			// Final height
			// int32_t height = MIN(roofSampleHeight, surfaceSampleHeight);
			// height = MIN(height, pillarSampleHeight);
			// return height + SEA_LEVEL - 1;

			int x4, y4, z4;
			uint64_t sha = getVoronoiSHA(worldseed);
			voronoiAccess3D(sha, coordinate->x, SEA_LEVEL, coordinate->z, &x4, &y4, &z4);
			for (int largeBiomes = 0; largeBiomes <= 1; ++largeBiomes) {
				setBiomeSeed(&biomeNoise, worldseed, largeBiomes);
				if (sampleBiomeNoise(&biomeNoise, NULL, x4, y4, z4, NULL, 0) != frozen_ocean) continue;

				outputString("%" PRId64 "%s\t%" PRId32 "\t%" PRId32 "\n", worldseed, largeBiomes ? " Large Biomes" : "", coordinate->x, coordinate->z);
			}
		}
	} while (getNextInteger(NULL, &worldseed));
	return NULL;
}