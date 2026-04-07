#include "../precomputedConfigurations.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

STRUCT(SamplingParameters) {
    int64_t minimum, maximum;
};

// Filepath to print configurations to.
const char *const restrict FILEPATH = "./precomputedConfigurations.h"; // This still feels wrong somehow.

// From precomputedConfigurations.h
const NormalNoiseConfiguration NORMAL_NOISE_CONFIGURATION = ICEBERG_PILLAR_ROOF_CONFIGURATION;
// From your specific use case
const char *const restrict SEARCH_NAME = "tallest_iceberg";
const bool FIND_POSITIVE_MAXIMUM = true;
const SamplingParameters X_PARAMETERS = {-WORLD_HALF_LENGTH, WORLD_HALF_LENGTH - 1};
const SamplingParameters Y_PARAMETERS = {-WORLD_HALF_LENGTH, WORLD_HALF_LENGTH - 1};
const SamplingParameters Z_PARAMETERS = {-WORLD_HALF_LENGTH, WORLD_HALF_LENGTH - 1};
// Must be in range [0., 1.]
double TOLERANCE = 0.0438;

static inline const char* needsDecimal(double value) {
    return value == floor(value) ? "." : "";
}

int main() {
    // Attempt to open file
    FILE *file = fopen(FILEPATH, "a");
    if (!file) return 1;

    // Get configuration
    SearchConfiguration configuration;
    if (!initializeSearchConfiguration(
        &configuration,
        &NORMAL_NOISE_CONFIGURATION,
        FIND_POSITIVE_MAXIMUM,
        X_PARAMETERS.minimum, X_PARAMETERS.maximum,
        Y_PARAMETERS.minimum, Y_PARAMETERS.maximum,
        Z_PARAMETERS.minimum, Z_PARAMETERS.maximum,
        TOLERANCE
    )) {
        printf("Configuration could not be initialized with the provided parameters.\n");
        return 1;
    };

    char uppercase[500];
    // Convert search name to uppercase
    strncpy(uppercase, SEARCH_NAME, sizeof(uppercase)/sizeof(*uppercase));
    for (size_t i = 0; uppercase[i] != '\0'; ++i) uppercase[i] = toupper(uppercase[i]);

    // Search name
    fprintf(file, "static const SearchConfiguration %s_SEARCH_CONFIGURATION = {\n", uppercase);
    // X cardinal attributes
    fprintf(file, "\t{%" PRId32 ", %" PRId32 ", %g%s}, // %s\n", configuration.x.minCoordinate, configuration.x.maxCoordinate, configuration.x.tolerance, needsDecimal(configuration.x.tolerance), "x");
    // Y cardinal attributes
    fprintf(file, "\t{%" PRId32 ", %" PRId32 ", %g%s}, // %s\n", configuration.y.minCoordinate, configuration.y.maxCoordinate, configuration.y.tolerance, needsDecimal(configuration.y.tolerance), "y");
    // Z cardinal attributes
    fprintf(file, "\t{%" PRId32 ", %" PRId32 ", %g%s}, // %s\n", configuration.z.minCoordinate, configuration.z.maxCoordinate, configuration.z.tolerance, needsDecimal(configuration.z.tolerance), "z");
    // Minimum or maximum
    fprintf(file, "\t%s,\n", configuration.findPositiveMaximum ? "true" : "false");
    // Maximum coordinates and reversal attribute
    fprintf(file, "\t%" PRIu64 ", %s,\n", configuration.maxPossibleCoordinates, configuration.shouldReverseCoordinates ? "true" : "false");
    fprintf(file, "};\n");
    fprintf(file, "\n");
}