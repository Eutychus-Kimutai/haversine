#include "uniform.h"
#include "headers.h"

// Initialize the xorshift32 random number generator with a seed
void xorshift32_init(Xorshift32 *rng, uint32_t seed) {
  rng->state = (seed != 0) ? seed : 0x9E3779B9u;
}

// Generate the next random number using xorshift32 algorithm
uint32_t xorshift32_next(Xorshift32 *rng) {
  uint32_t x = rng->state;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  rng->state = x;
  return x;
}

// Generate a random double in the range [0, 1)
static double next_unit_double(Xorshift32 *rng) {
  return (double)xorshift32_next(rng) / 4294967296.0;
}

// Generate a random double in the range [min, max)
double random_gen(Xorshift32 *rng, double min, double max) {
  return min + (max - min) * next_unit_double(rng);
}

// Generate a pair of random coordinates (x0, y0) and (x1, y1)
void generate_uniform_pair(Xorshift32 *rng, Pair *pair) {
  pair->x0 = random_gen(rng, LON_MIN, LON_MAX);
  pair->x1 = random_gen(rng, LON_MIN, LON_MAX);
  pair->y0 = random_gen(rng, LAT_MIN, LAT_MAX);
  pair->y1 = random_gen(rng, LAT_MIN, LAT_MAX);
}
