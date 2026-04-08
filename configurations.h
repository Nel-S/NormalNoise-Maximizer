#ifndef NORMALNOISES_H
#define NORMALNOISES_H

#include <math.h>
#include <stdbool.h>
#include "cubiomes\rng.h"

#ifndef MIN
	#define MIN(X, Y) ((X) < (Y) ? (X) : (Y))
#endif
#ifndef MAX
	#define MAX(X, Y) ((X) > (Y) ? (X) : (Y))
#endif

static const size_t MAX_NORMAL_NOISE_OCTAVES = 32; // Blame Jagged noise.
static const int32_t WORLD_HALF_LENGTH = 30000000;

// From Cubiomes
static const Xoroshiro OCTAVE_HASHES[] = {
	{0xd50708086cef4d7c, 0x6e1651ecc7f43309}, // MD5 "octave_0"
	{0xdffa22b534c5f608, 0xb9b67517d3665ca9}, // MD5 "octave_-1"
	{0xb4a24d7a84e7677b, 0x023ff9668e89b5c4}, // MD5 "octave_-2"
	{0x53d39c6752dac858, 0xbcd1c5a80ab65b3e}, // MD5 "octave_-3"
	{0xbd90d5377ba1b762, 0xc07317d419a7548d}, // MD5 "octave_-4"
	{0x6d7b49e7e429850a, 0x2e3063c622a24777}, // MD5 "octave_-5"
	{0xe51c98ce7d1de664, 0x5f9478a733040c45}, // MD5 "octave_-6"
	{0xf11268128982754f, 0x257a1d670430b0aa}, // MD5 "octave_-7"
	{0x0ef68ec68504005e, 0x48b6bf93a2789640}, // MD5 "octave_-8"
	{0x082fe255f8be6631, 0x4e96119e22dedc81}, // MD5 "octave_-9"
	{0x36d326eed40efeb2, 0x5be9ce18223c636a}, // MD5 "octave_-10"
	{0x0fd787bfbc403ec3, 0x74a4a31ca21b48b8}, // MD5 "octave_-11"
	{0xb198de63a8012672, 0x7b84cad43ef7b5a8}, // MD5 "octave_-12"
	{0xd1fc8a05be565eca, 0xdc2a3915cbdda25b}, // MD5 "octave_-13"
	{0xfc0027cef9683114, 0xb758d3954dcbfdd3}, // MD5 "octave_-14"
	{0x7eee475a921c6cf5, 0xf2bd39426f8da413}, // MD5 "octave_-15"
	{0xc613bf766619f992, 0x954753f86691b86a}, // MD5 "octave_-16"
};

static const double IDEAL_PERLIN_FRACTIONS[] = {
	0.35525670647621155,
	0.48149221390485764,
	0.5,
	0.5185077860951424,
	0.6447433084249496
};

STRUCT(OctaveCardinalConfiguration) {
	double numerator;
	// NOTE: Is int32_t too small?
	int32_t numeratorInverseModPeriod;
	double addend;
	// NOTE: Is int32_t too small?
	int32_t period;
};

STRUCT(OctaveConfiguration) {
	OctaveCardinalConfiguration x, y, z;
	Xoroshiro hash;
	size_t _hashIndex; // Temporary
};

/* TODO: See if non-xoroshiro128++ noises use the identical initialization process.
   If so, maybe add support for other PRNGs. */
STRUCT(NormalNoiseConfiguration) {
	OctaveConfiguration octaves[32]; // MAX_NORMAL_NOISE_OCTAVES
	size_t octavesCount;
	int32_t xScale, yScale, zScale;
	Xoroshiro noiseHash;
};

STRUCT(SearchCardinalConfiguration) {
	// NOTE: Is int32_t too small?
	int32_t minCoordinate, maxCoordinate;
	double tolerance;
};

// TODO: Add something specifying the best order to check the axes (ranked by getMaxAxesCoordinates()?)
STRUCT(SearchConfiguration) {
	SearchCardinalConfiguration x, y, z;
	bool searchForPositive;
	uint64_t maxPossibleCoordinates;
	bool shouldReverseCoordinates;
};

/* Initializes a NormalNoiseConfiguration for the specified noise.
   - configuration: Memory reference to the desired configuration object.
   - name: The internal name of the noise. For example, "minecraft:temperature".
        For Java 1.18+, this can be found in net.minecraft.world.level.levelgen.Noises.
   - initialOctave: The first octave of the noise. This should be <= 0.
   - amplitudes and amplitudesCount: An array containing the octave's amplitudes, as well as the array's size.
        For Java 1.18+, this can be found in net.minecraft.data.worldgen.NoiseData.
   - [xyz]SamplingNumerator and ...SamplingDenominator: The numerator/denominator that the x/y/z-coordinates 
     are multiplied by when the noise is sampled. For example, Iceberg Pillar's x- and z-coordinates are
     multiplied by 128/100 when sampling. (Axes without multipliers can be represented as
     numerator/denominator = 1/1.) SamplingDenominator must be nonzero.
   - [xyz]Scale: The scale that the noise exists at relative to the 1:1 block-level scale. For example,
     Vegetation's x- and z-coordinates are sampled on a 1:4-block scale (then later interpolated to each 
     individual block), while the y-coordinate is fixed to a constant and therefore has a scale of 0.
     Scales must be non-negative.
        These can be found in whichever location the climate is sampled from. For Java 1.18+, these will 
        generally be methods referencing net.minecraft.level.levelgen.synth.NormalNoise's method
        getValue(double, double, double).
   Returns whether the configuration could successfully be initialized.
*/
bool initializeNormalNoiseConfiguration(
	NormalNoiseConfiguration *const configuration,
	char *name,
	int32_t initialOctave,
	const double *const amplitudes, size_t amplitudesCount,
	int32_t xSamplingNumerator, int32_t xSamplingDenominator, double xSamplingAddend, int32_t xScale,
	int32_t ySamplingNumerator, int32_t ySamplingDenominator, double ySamplingAddend, int32_t yScale,
	int32_t zSamplingNumerator, int32_t zSamplingDenominator, double zSamplingAddend, int32_t zScale
);

bool initializeSearchConfiguration(
	SearchConfiguration *const configuration,
	const NormalNoiseConfiguration *const normalNoise,
	bool searchForPositive,
	int32_t xMinCoordinate, int32_t xMaxCoordinate,
	int32_t yMinCoordinate, int32_t yMaxCoordinate,
	int32_t zMinCoordinate, int32_t zMaxCoordinate,
	double tolerance
);

#endif