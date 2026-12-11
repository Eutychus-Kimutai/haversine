#ifndef headers_h
#define headers_h
#include <stdint.h>

typedef struct {
  double x0;
  double y0;
  double x1;
  double y1;
} Pair;


static const double LON_MIN = -180.0;
static const double LON_MAX = 180.0;
static const double LAT_MIN = -90.0;
static const double LAT_MAX = 90.0;

typedef struct {
  uint32_t state;
} Xorshift32;

void xorshift32_init(Xorshift32 *rng, uint32_t seed);
uint32_t xorshift32_next(Xorshift32 *rng);
double random_gen(Xorshift32 *rng, double min, double max);

#endif 
