#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cluster.h"
#include "generatejson.h"

int main(int argc, char **argv) {
    int pair_count = 100;
    uint32_t seed = 12345u;
    const char *sampleType = "uniform";
    if (argc > 1) {
        sampleType = argv[1];
    }
    if (argc > 2) {
        pair_count = atoi(argv[2]);
    }
    if (argc > 3) {
        seed = (uint32_t)atoi(argv[3]);
    }

    if (pair_count <= 0) {
        fprintf(stderr, "pair_count must be a positive integer\n");
        return 1;
    }

    if (strcmp(sampleType, "uniform") == 0) {
        generate_json(pair_count, seed);
        return 0;
    } else if (strcmp(sampleType, "cluster") == 0) {
        ClusterManager manager;
        init_cluster(&manager, 4, 0.5, seed); // Initialize with 4 clusters and 50% same-cluster probability
        gen_cluster_json(&manager, pair_count, seed);
        return 0;
    } else if (strcmp(sampleType, "cluster_test") == 0) {

        ClusterManager manager;
        init_cluster(&manager, 4, 0.5, seed); // Initialize with 4 clusters and 50% same-cluster probability
        run_cluster_test(&manager, pair_count, seed);
        return 0;
    } else {
        printf("Unknown sample type: %s\n", sampleType);
        return 1;
    }
    return 0;
}
