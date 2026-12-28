#include "generatejson.h"
#include "profiler/profile.h"

#include <cJSON.h>
#include <stdio.h>

#include "cluster.h"
#include "haversine.h"
#include "headers.h"
#include "uniform.h"

static int write_json_to_file(const cJSON *node, const char *path) {
    FILE *fp = fopen(path, "w");
    if (fp == NULL) {
        fprintf(stderr, "failed to open %s for writing\n", path);
        return -1;
    }

    char *json_string = cJSON_PrintUnformatted(node);
    if (json_string == NULL) {
        fprintf(stderr, "failed to print JSON to string\n");
        fclose(fp);
        return -1;
    }

    int rc = 0;
    if (fprintf(fp, "%s\n", json_string) < 0) {
        fprintf(stderr, "failed to write JSON to %s\n", path);
        rc = -1;
    }

    cJSON_free(json_string);
    fclose(fp);
    return rc;
}

void generate_json(int pair_count, uint32_t seed) {
    if (pair_count <= 0) {
        fprintf(stderr, "generate_json: pair_count must be positive\n");
        return;
    }

    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        fprintf(stderr, "generate_json: failed to create JSON object\n");
        return;
    }

    cJSON *json_array = cJSON_CreateArray();
    if (json_array == NULL) {
        fprintf(stderr, "generate_json: failed to create JSON array\n");
        cJSON_Delete(root);
        return;
    }

    if (!cJSON_AddItemToObject(root, "pairs", json_array)) {
        fprintf(stderr, "generate_json: failed to attach pairs array\n");
        cJSON_Delete(json_array);
        cJSON_Delete(root);
        return;
    }

    Xorshift32 rng;
    xorshift32_init(&rng, seed);

    double sum = 0.0;
    double min_distance = 0.0;
    double max_distance = 0.0;

    printf("{\"pairs\" :[\n");
    Profiler profiler = {0};
    ProfBegin(&profiler, "loop_generate_json");
    for (int i = 0; i < pair_count; i++) {
        Pair pair;
        generate_uniform_pair(&rng, &pair);

        double distance = ReferenceHaversine(pair.x0, pair.y0, pair.x1, pair.y1, EARTH_RADIUS_KM);

        if (i == 0) {
            min_distance = distance;
            max_distance = distance;
        } else {
            if (distance < min_distance) {
                min_distance = distance;
            }
            if (distance > max_distance) {
                max_distance = distance;
            }
        }
        sum += distance;

        cJSON *nested_obj = cJSON_CreateObject();
        if (nested_obj == NULL) {
            goto fail;
        }

        if (cJSON_AddNumberToObject(nested_obj, "x0", pair.x0) == NULL || cJSON_AddNumberToObject(nested_obj, "y0", pair.y0) == NULL ||
            cJSON_AddNumberToObject(nested_obj, "x1", pair.x1) == NULL || cJSON_AddNumberToObject(nested_obj, "y1", pair.y1) == NULL) {
            cJSON_Delete(nested_obj);
            goto fail;
        }

        if (!cJSON_AddItemToArray(json_array, nested_obj)) {
            cJSON_Delete(nested_obj);
            goto fail;
        }

        char *nested_json = cJSON_PrintUnformatted(nested_obj);
        if (nested_json == NULL) {
            goto fail;
        }

        if (i > 0) {
            printf(",\n");
        }
        printf("%s", nested_json);
        cJSON_free(nested_json);
    }
    ProfEnd(&profiler);
    ProfPrint(&profiler);
    printf("\n]\n}\n");

    double mean = sum / (double)pair_count;
    fprintf(stderr,
            "seed=%u pairs=%d sampling=uniform_degrees radius=%.1f "
            "mean=%.6f min=%.6f max=%.6f\n",
            (unsigned)seed, pair_count, EARTH_RADIUS_KM, mean, min_distance, max_distance);

    // {"pairs":[{"x0":x0,"y0":y0,"x1":x1,"y1":y1},...]}
    write_json_to_file(root, "uniform_pairs.json");

    cJSON_Delete(root);
    return;

fail:
    fprintf(stderr, "generate_json: failed while building JSON\n");
    cJSON_Delete(root);
}

void gen_cluster_json(const ClusterManager *manager, int pair_count, uint32_t seed) {
    if (manager == NULL || pair_count <= 0) {
        fprintf(stderr, "gen_cluster_json: invalid arguments\n");
        return;
    }

    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        fprintf(stderr, "gen_cluster_json: failed to create JSON object\n");
        return;
    }

    cJSON *json_array = cJSON_CreateArray();
    if (json_array == NULL) {
        fprintf(stderr, "gen_cluster_json: failed to create JSON array\n");
        cJSON_Delete(root);
        return;
    }

    if (!cJSON_AddItemToObject(root, "pairs", json_array)) {
        fprintf(stderr, "gen_cluster_json: failed to attach pairs array\n");
        cJSON_Delete(json_array);
        cJSON_Delete(root);
        return;
    }

    Xorshift32 rng;

    xorshift32_init(&rng, seed);
    printf("{\"pairs\" :[\n");
    double sum = 0.0;
    double min_distance = 0.0;
    double max_distance = 0.0;
    int valid_count = 0;
    // double same_count = 0;
    // double cross_count = 0;

    for (int i = 0; i < pair_count; i++) {
        Pair pair;
        if (gen_cluster_pair(manager, &rng, &pair) != 0) {
            fprintf(stderr, "gen_cluster_json: failed to generate cluster pairs\n");
            continue;
        }
        double distance = ReferenceHaversine(pair.x0, pair.y0, pair.x1, pair.y1, EARTH_RADIUS_KM);

        if (valid_count == 0) {
            min_distance = distance;
            max_distance = distance;
        } else {
            if (distance < min_distance) {
                min_distance = distance;
            }
            if (distance > max_distance) {
                max_distance = distance;
            }
        }
        sum += distance;
        cJSON *nested_obj = cJSON_CreateObject();
        if (nested_obj == NULL) {
            goto fail;
        }
        if (cJSON_AddNumberToObject(nested_obj, "x0", pair.x0) == NULL || cJSON_AddNumberToObject(nested_obj, "y0", pair.y0) == NULL ||
            cJSON_AddNumberToObject(nested_obj, "x1", pair.x1) == NULL || cJSON_AddNumberToObject(nested_obj, "y1", pair.y1) == NULL) {
            cJSON_Delete(nested_obj);
            goto fail;
        }

        if (!cJSON_AddItemToArray(json_array, nested_obj)) {
            cJSON_Delete(nested_obj);
            goto fail;
        }

        char *nested_json = cJSON_PrintUnformatted(nested_obj);
        if (nested_json == NULL) {
            goto fail;
        }

        if (valid_count > 0) {
            printf(",\n");
        }
        printf("%s", nested_json);
        cJSON_free(nested_json);
        valid_count++;
    }

    printf("\n]\n}\n");

    double mean = (valid_count > 0) ? (double)sum / valid_count : 0.0;
    fprintf(stderr, "seed=%u pairs=%d sampling=cluster radius=%.1f mean=%.6f min=%.6f max=%.6f\n", (unsigned)seed, pair_count,
            EARTH_RADIUS_KM, mean, min_distance, max_distance);

    // the format is {"pairs":[{"x0":x0,"y0":y0,"x1":x1,"y1":y1},...]}
    write_json_to_file(root, "cluster_pairs.json");

    cJSON_Delete(root);
    return;

fail:
    fprintf(stderr, "gen_cluster_json: failed while building JSON\n");
    cJSON_Delete(root);
}
