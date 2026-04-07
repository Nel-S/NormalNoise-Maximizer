#include "../normalNoises.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

STRUCT(SamplingParameters) {
    int64_t numerator, denominator;
    double addend;
    int64_t scale;
};

// Filepath to print configurations to.
const char *const restrict FILEPATH = ".\\precomputedConfigurations.h"; // This just feels wrong somehow.

// From net.minecraft.world.level.levelgen.Noises
char *name = "minecraft:temperature_large";
// From net.minecraft.data.worldgen.NoiseData
const double AMPLITUDES[] = {1.5, 0.0, 1.0, 0.0, 0.0, 0.0};
const int32_t INITIAL_OCTAVE = -10 - 2;
// From whichever location(s) the noise is sampled:
// - all references to net.minecraft.world.level.levelgen.synth.NormalNoise#getValue(double, double, double)
// - net.minecraft.world.level.levelgen.SurfaceSystem
const SamplingParameters X_PARAMETERS = {1, 1, 0., 4};
const SamplingParameters Y_PARAMETERS = {0, 1, 0., 0};
const SamplingParameters Z_PARAMETERS = {1, 1, 0., 4};

static inline const char* needsDecimal(double value) {
    return value == floor(value) ? "." : "";
}

int main() {
    // Attempt to open file
    FILE *file = fopen(FILEPATH, "a");
    if (!file) return 1;

    // Get configuration
    NormalNoiseConfiguration configuration;
    if (!initializeNormalNoiseConfiguration(
        &configuration,
        name,
        INITIAL_OCTAVE,
        AMPLITUDES,
        sizeof(AMPLITUDES)/sizeof(*AMPLITUDES),
        X_PARAMETERS.numerator, X_PARAMETERS.denominator, X_PARAMETERS.addend, X_PARAMETERS.scale, 
        Y_PARAMETERS.numerator, Y_PARAMETERS.denominator, Y_PARAMETERS.addend, Y_PARAMETERS.scale,
        Z_PARAMETERS.numerator, Z_PARAMETERS.denominator, Z_PARAMETERS.addend, Z_PARAMETERS.scale
    )) {
        printf("Configuration could not be initialized with the provided parameters.\n");
        return 1;
    };

    // Get noise identifier without prefix
    char uppercase[500];
    size_t identifierIndex = 0;
    while (identifierIndex < sizeof(uppercase)/sizeof(*uppercase) && name[identifierIndex] != '\0' && name[identifierIndex] != ':') ++identifierIndex;
    if (name[identifierIndex] != ':' || name[++identifierIndex] == '\0') {
        printf("NormalNoise names must begin with a namespace ending with \":\", followed by the noise identifier.");
        return 1;
    }
    // Convert identifier to uppercase
    strncpy(uppercase, name + identifierIndex, sizeof(uppercase)/sizeof(*uppercase) - identifierIndex);
    for (size_t i = 0; uppercase[i] != '\0'; ++i) uppercase[i] = toupper(uppercase[i]);

    // Identifier
    fprintf(file, "static const NormalNoiseConfiguration %s_CONFIGURATION = {\n", uppercase);
    // Octaves
    fprintf(file, "\t{\n");
    for (size_t i = 0; i < configuration.octavesCount; ++i) {
        const OctaveConfiguration *const octave = &configuration.octaves[i];
        // Octave name
        fprintf(file, "\t\t// %zd.%s\n", i/2, i & 1 ? "B" : "A");
        fprintf(file, "\t\t{\n");
        // X cardinal attributes
        fprintf(file, "\t\t\t{%g%s, %" PRId32 ", %g%s, %" PRId32 "}, // %s\n", octave->x.numerator, needsDecimal(octave->x.numerator), octave->x.numeratorInverseModPeriod, octave->x.addend, needsDecimal(octave->x.addend), octave->x.period, "x");
        // Y cardinal attributes
        fprintf(file, "\t\t\t{%g%s, %" PRId32 ", %g%s, %" PRId32 "}, // %s\n", octave->y.numerator, needsDecimal(octave->y.numerator), octave->y.numeratorInverseModPeriod, octave->y.addend, needsDecimal(octave->y.addend), octave->y.period, "y");
        // Z cardinal attributes
        fprintf(file, "\t\t\t{%g%s, %" PRId32 ", %g%s, %" PRId32 "}, // %s\n", octave->z.numerator, needsDecimal(octave->z.numerator), octave->z.numeratorInverseModPeriod, octave->z.addend, needsDecimal(octave->z.addend), octave->z.period, "z");
        // Octave hash
        fprintf(file, "\t\t\tOCTAVE_HASHES[%zd],\n", octave->_hashIndex);
        fprintf(file, "\t\t},\n");
    }
    fprintf(file, "\t},\n");
    // Octave count and cardinal scales
    fprintf(file, "\t%zd, %" PRId32 ", %" PRId32 ", %" PRId32 ",\n", configuration.octavesCount, configuration.xScale, configuration.yScale, configuration.zScale);
    // Noise hash
    fprintf(file, "\t// MD5 \"%s\"\n", name);
    fprintf(file, "\t{0x%" PRIx64 ", 0x%" PRIx64 "},\n", configuration.noiseHash.lo, configuration.noiseHash.hi);
    fprintf(file, "};\n");
    fprintf(file, "\n");
}