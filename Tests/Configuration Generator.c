#include "../normalNoises.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

// Filepath to print configurations to
// const char *FILEPATH = ".\\Noise Configurations.txt";
const char *FILEPATH = ".\\PrecomputedNormalNoises.h"; // This just feels wrong.

// From net.minecraft.world.level.levelgen.Noises
char *name = "minecraft:offset";
// From net.minecraft.data.worldgen.NoiseData
const double AMPLITUDES[] = {1.0, 2.0, 1.0, 0.0, 0.0, 0.0};
const int32_t INITIAL_OCTAVE = -3;
// From whichever location(s) the noise is sampled:
// - all references to net.minecraft.world.level.levelgen.synth.NormalNoise#getValue(double, double, double)
// - net.minecraft.world.level.levelgen.SurfaceSystem
const bool HAS_2D_SAMPLES = true;
const int32_t SAMPLING_NUMERATOR = 1;
const int32_t SAMPLING_DENOMINATOR = 1;

int main() {
    FILE *file = fopen(FILEPATH, "a");
    if (!file) return 1;

    NormalNoiseConfiguration configuration;
    if (!initializeConfiguration(
        &configuration,
        name,
        INITIAL_OCTAVE,
        AMPLITUDES,
        sizeof(AMPLITUDES)/sizeof(*AMPLITUDES),
        // From wherever the noise is sampled
        HAS_2D_SAMPLES,
        SAMPLING_NUMERATOR,
        SAMPLING_DENOMINATOR
    )) {
        printf("Configuration could not be initialized with the provided parameters.\n");
        return 1;
    };
    // printf("Noise hash: {%" PRIx64 ", %" PRIx64 "}\n", configuration.noiseHash.lo, configuration.noiseHash.hi);
    // printf("Noise uses 2D samples: %s\n", configuration.has2DSamples ? "True" : "False");
    // printf("Noise octave count: %zd\n", configuration.octavesCount);
    // for (size_t i = 0; i < configuration.octavesCount; ++i) {
    //     printf("Octave %zd:\n", i);
    //     const OctaveConfiguration *const octave = &configuration.octaves[i];
    //     printf("\tHash: {%" PRIx64 ", %" PRIx64 "}\n", octave->hash.lo, octave->hash.hi);
    //     printf("\tNumerator: %g.\n", octave->numerator);
    //     printf("\tNumerator inverse modulo period: %" PRId32 "\n", octave->numeratorInverseModPeriod);
    //     printf("\tPeriod: %" PRId32 "\n", octave->period);
    // }

    char uppercase[500];
    strcpy(uppercase, name + strlen("minecraft:"));
    for (size_t i = 0; uppercase[i] != '\0'; ++i) uppercase[i] = toupper(uppercase[i]);
    fprintf(file, "static const NormalNoiseConfiguration %s_CONFIGURATION = {\n", uppercase);
    fprintf(file, "\t{\n");
    for (size_t i = 0; i < configuration.octavesCount; ++i) {
        const OctaveConfiguration *const octave = &configuration.octaves[i];
        fprintf(file, "\t\t// %s.%zd\n", i & 1 ? "B" : "A", i/2);
        fprintf(file, "\t\t{\n");
        fprintf(file, "\t\t\t%g.,\n", octave->numerator);
        fprintf(file, "\t\t\t%" PRId32 ",\n", octave->numeratorInverseModPeriod);
        fprintf(file, "\t\t\t%" PRId32 ",\n", octave->period);
        fprintf(file, "\t\t\tOCTAVE_HASHES[%zd],\n", octave->_hashIndex);
        fprintf(file, "\t\t},\n");
    }
    fprintf(file, "\t},\n");
    fprintf(file, "\t%zd,\n", configuration.octavesCount);
    fprintf(file, "\t// MD5 \"%s\"\n", name);
    fprintf(file, "\t{0x%" PRIx64 ", 0x%" PRIx64 "},\n", configuration.noiseHash.lo, configuration.noiseHash.hi);
    fprintf(file, "\t%s\n", configuration.has2DSamples ? "true" : "false");
    fprintf(file, "};\n");
    fprintf(file, "\n");
}