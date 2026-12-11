#ifndef GENERATEJSON_H
#define GENERATEJSON_H

#include <stdint.h>
#include "cluster.h"
#include "headers.h"

void generate_json(int pair_count, uint32_t seed);
void gen_cluster_json(const ClusterManager *manager, int pair_count, uint32_t seed);

#endif
