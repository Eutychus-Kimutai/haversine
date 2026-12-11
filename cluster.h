#ifndef CLUSTER_H
#define CLUSTER_H

#include <stdint.h>
#include "headers.h"

typedef struct {
  double center_lon;
  double center_lat;
  double lon_spread;
  double lat_spread;
  double weight;
} Cluster;

typedef struct {
  Cluster *clusters;
  int cluster_count;
  double same_cluster_probability;
  double total_weight;
} ClusterManager;

void init_cluster(ClusterManager *manager, int cluster_count, double same_cluster_probability, int seed);

void run_cluster_test(const ClusterManager *manager, int pair_count,
                      uint32_t seed);
int gen_cluster_pair(const ClusterManager *manager, Xorshift32 *rng, Pair *pairs);
#endif
