#include "../precomputedConfigurations.h"
#include "../maxAmplitude.h"
#include <stdio.h>

const uint64_t WORLDSEEDS_TO_CHECK = 100000000;

int main() {

	// Pos3 coordinates[TALLEST_ICEBERG_SEARCH_CONFIGURATION.maxPossibleCoordinates];
	Pos3 coordinates[10];

	for (uint64_t worldseed = 0; worldseed < WORLDSEEDS_TO_CHECK; ++worldseed) {
		size_t coordinatesSize = getCoordinatesWithinTolerance(
			&ICEBERG_PILLAR_ROOF_CONFIGURATION,
			&TALLEST_ICEBERG_SEARCH_CONFIGURATION,
			worldseed,
			NULL, 0,
			coordinates, sizeof(coordinates)/sizeof(*coordinates)
		);
		if (!coordinatesSize) continue;
		printf("%" PRId64 ": %zd\n", worldseed, coordinatesSize);
	}
	return 0;
}