#include "cluster.h"
#include "haversine.h"
#include "headers.h"

#include <stdio.h>
#define MAX_CLUSTER_COUNT 4

int pick_weighted_cluster(const ClusterManager *manager, Xorshift32 *rng, double total_weight) {
    if (manager == NULL || rng == NULL || manager->cluster_count <= 0 || total_weight <= 0.0) {
        fprintf(stderr, "pick_weighted_cluster: invalid cluster configuration\n");
        return -1;
    }

    double u = random_gen(rng, 0.0, total_weight);
    double cumulative_weight = 0.0;

    for (int i = 0; i < manager->cluster_count; i++) {
        cumulative_weight += manager->clusters[i].weight;
        if (u < cumulative_weight) {
            return i;
        }
    }

    return -1;
}

void pick_paired_clusters(const ClusterManager *manager, Xorshift32 *rng, int *cluster_a, int *cluster_b, double total_weight) {
    if (manager == NULL || rng == NULL || cluster_a == NULL || cluster_b == NULL) {
        return;
    }

    *cluster_a = pick_weighted_cluster(manager, rng, total_weight);
    if (*cluster_a < 0) {
        *cluster_b = -1;
        return;
    }

    *cluster_b = *cluster_a;

    if (manager->cluster_count <= 1) {
        return;
    }

    double rand_val = random_gen(rng, 0.0, 1.0);
    if (rand_val >= manager->same_cluster_probability) {
        // Pick a different cluster by weight. Bound the attempts so a
        // configuration with no other positive-weight cluster cannot loop forever.
        for (int attempt = 0; attempt < manager->cluster_count * 8; attempt++) {
            int candidate = pick_weighted_cluster(manager, rng, total_weight);
            if (candidate >= 0 && candidate != *cluster_a) {
                *cluster_b = candidate;
                return;
            }
        }
        // No distinct cluster could be selected; fall back to same-cluster.
        *cluster_b = *cluster_a;
    }
}

void init_cluster(ClusterManager *manager, int cluster_count, double same_cluster_probability, int seed) {
    static Cluster clusters[4];

    Xorshift32 config_rng;
    xorshift32_init(&config_rng, seed);

    // Create 4 clusters with random centers and spreads

    double total_weight = 0.0;
    for (int i = 0; i < cluster_count; i++) {
        clusters[i].center_lon = random_gen(&config_rng, LON_MIN, LON_MAX);
        // cennter_lat is limited to -60 to 60 to avoid polar regions where the clusters would be too small
        clusters[i].center_lat = random_gen(&config_rng, -60.0, 60.0);
        // lat_spread is limited to 0.5 to 10 degrees to avoid clusters that are too small or too large
        clusters[i].lon_spread = random_gen(&config_rng, 0.5, 15.0);
        clusters[i].lat_spread = random_gen(&config_rng, 0.5, 10.0);
        clusters[i].weight = random_gen(&config_rng, 0.1, 1.0);
        total_weight += clusters[i].weight;
    }

    manager->clusters = clusters;
    manager->cluster_count = cluster_count;
    manager->same_cluster_probability = same_cluster_probability;
    manager->total_weight = total_weight;
}

void gen_point_in_cluster(const Cluster *cluster, Xorshift32 *rng, double *lon, double *lat) {
    if (cluster == NULL || rng == NULL || lon == NULL || lat == NULL)
        return;

    *lon = cluster->center_lon + random_gen(rng, -cluster->lon_spread, cluster->lon_spread);
    *lat = cluster->center_lat + random_gen(rng, -cluster->lat_spread, cluster->lat_spread);
    // clamp the values to valid ranges longitudes are wrapped
    while (*lon < -180.0)
        *lon += 360.0;
    while (*lon > 180.0)
        *lon -= 360.0;
    if (*lat < -90.0)
        *lat = -90.0;
    if (*lat > 90.0)
        *lat = 90.0;
}

int gen_cluster_pair(const ClusterManager *manager, Xorshift32 *rng, Pair *pairs) {
    if (manager == NULL || rng == NULL || pairs == NULL) {
        return -1;
    }
    int cluster_a = -1;
    int cluster_b = -1;

    pick_paired_clusters(manager, rng, &cluster_a, &cluster_b, manager->total_weight);
    if (cluster_a < 0 || cluster_b < 0) {
        fprintf(stderr, "gen_cluster_pair: failed to pick clusters\n");
        return -1;
    }
    Cluster *cluster1 = &manager->clusters[cluster_a];
    Cluster *cluster2 = &manager->clusters[cluster_b];
    gen_point_in_cluster(cluster1, rng, &pairs->x0, &pairs->y0);
    gen_point_in_cluster(cluster2, rng, &pairs->x1, &pairs->y1);
    return 0;
}

void run_cluster_test(const ClusterManager *manager, int pair_count, uint32_t seed) {
    if (manager == NULL || pair_count <= 0) {
        fprintf(stderr, "run_cluster_test: invalid arguments\n");
        return;
    }

    Xorshift32 rng;
    xorshift32_init(&rng, seed);

    int valid_count = 0;
    double max_distance = 0;
    double min_distance = 0;
    double sum = 0;

    printf("Cluster test path:\n");
    Pair pair;

    for (int i = 0; i < pair_count; i++) {
        //
        if (gen_cluster_pair(manager, &rng, &pair) != 0) {
            fprintf(stderr, "run_cluster_test: failed to generate cluster pairs\n");
            continue;
        }
        double distance = ReferenceHaversine(pair.x0, pair.y0, pair.x1, pair.y1, EARTH_RADIUS_KM);
        printf("Pair %d: pointA (%f, %f), pointB (%f, %f), distance %f km\n", i, pair.x0, pair.y0, pair.x1, pair.y1, distance);

        if (valid_count == 0) {
            max_distance = distance;
            min_distance = distance;
        } else {
            if (distance > max_distance)
                max_distance = distance;
            if (distance < min_distance)
                min_distance = distance;
        }
        sum += distance;
        valid_count++;
    }
    double average_distance = (valid_count > 0) ? (double)sum / valid_count : 0.0;
    printf("Cluster test summary: valid_count %d, max_distance %f km, min_distance %f km, "
           "average_distance %f km\n",
           valid_count, max_distance, min_distance, average_distance);
}
