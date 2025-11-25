# Gratable Hash Table

Header-only [Swiss Table](https://abseil.io/about/design/swisstables) for C99.
Generate a tailored hash map by defining a few macros, then include `gratable.h`.

## Quick Start

```c
#include <stdint.h>

#define NAME my_map
#define KEY_T uint64_t
#define VAL_T int
#include "gratable.h"

int demo(void) {
  my_map map;
  if (my_map_init(&map, 0) != my_map_OK) {
    return 1;
  }

  my_map_put(&map, 42u, 7);
  int *value = my_map_get(&map, 42u);
  if (value) {
    /* ... */
  }

  my_map_clean(&map);
  return 0;
}
```

## Iteration Example

Iterators expose pointers to stored key/value pairs so you can update entries in
place or walk the table without extra copies.

```c
#include <stdint.h>

#define NAME my_map
#define KEY_T uint64_t
#define VAL_T int
#include "gratable.h"

void walk_map(void) {
  my_map map;
  if (my_map_init(&map, 0) != my_map_OK) {
    return;
  }

  for (uint64_t i = 0; i < 4; ++i) {
    my_map_put(&map, i, (int)(i * 10));
  }

  my_map_iter it;
  my_map_iter_init(&it, &map);

  uint64_t *key;
  int *val;
  while (my_map_iter_next(&it, &key, &val)) {
    *val += 1; /* mutate in place */
  }

  my_map_const_iter cit;
  my_map_const_iter_init(&cit, &map);
  const uint64_t *ckey;
  const int *cval;
  while (my_map_const_iter_next(&cit, &ckey, &cval)) {
    /* read-only iteration */
  }

  my_map_clean(&map);
}
```

## Custom Key Support

Supply your own hash and comparison functions for structured keys.

```c
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct {
  uint32_t id;
  char tag[8];
} record_key;

static inline uint64_t record_key_hash(record_key key) {
  /* simple mixer for the example; consider a stronger hash in production */
  uint64_t mix = ((uint64_t)key.id << 32) ^ (uint64_t)key.id;
  for (size_t i = 0; i < sizeof key.tag; ++i) {
    mix ^= (uint64_t)(unsigned char)key.tag[i] << ((i % 8) * 8);
    mix *= UINT64_C(0x9e3779b97f4a7c15);
  }
  return mix;
}

static inline bool record_key_equal(record_key a, record_key b) {
  return a.id == b.id && memcmp(a.tag, b.tag, sizeof a.tag) == 0;
}

#define NAME record_map
#define KEY_T record_key
#define VAL_T double
#define HASH_FN(k) record_key_hash(k)
#define CMP_FN(a, b) record_key_equal(a, b)
#include "gratable.h"

void custom_keys(void) {
  record_map map;
  if (record_map_init(&map, 0) != record_map_OK) {
    return;
  }

  record_key key = {.id = 7, .tag = "alpha"};
  record_map_put(&map, key, 3.14);

  double *value = record_map_get(&map, key);
  if (value) {
    /* ... */
  }

  record_map_clean(&map);
}
```

## Reserving Capacity

The table grows automatically, but you can pre-allocate space before large
insert batches.

```c
#include <stddef.h>
#include <stdint.h>

#define NAME bulk_map
#define KEY_T uint64_t
#define VAL_T uint64_t
#define LOAD_FACTOR 0.80f
#include "gratable.h"

void preload(size_t count) {
  bulk_map map;
  if (bulk_map_init(&map, 0) != bulk_map_OK) {
    return;
  }

  if (bulk_map_reserve(&map, count) != bulk_map_OK) {
    bulk_map_clean(&map);
    return;
  }

  for (uint64_t i = 0; i < count; ++i) {
    bulk_map_put(&map, i, i * 2);
  }

  bulk_map_clean(&map);
}
```

## Required Macros

- `NAME`: prefix for all generated symbols.
- `KEY_T`: key type.
- `VAL_T`: value type.

## Optional Macros

- `CMP_FN(a, b)`: equality comparison (defaults to `((a) == (b))`).
- `HASH_FN(key)`: key hash function. If not provided, a splitmix64 mixer is used; structured key types should override this.
- `LOAD_FACTOR`: target load factor (defaults to `0.875f`).
- `GRATE_DISABLE_SSE2`: define to force the scalar probing path even on SSE2-capable builds.

## API

All functions return `NAME_err_t` or pointers to stored values.

- `NAME_err_t NAME_init(NAME *map, size_t initial_capacity);`
- `NAME_err_t NAME_clean(NAME *map);`
- `VAL_T *NAME_get(NAME *map, KEY_T key);`
- `const VAL_T *NAME_const_get(const NAME *map, KEY_T key);`
- `NAME_err_t NAME_put(NAME *map, KEY_T key, VAL_T value);`
- `size_t NAME_size(const NAME *map);`
- `size_t NAME_capacity(const NAME *map);`
- `void NAME_iter_init(NAME_iter *it, NAME *map);`
- `bool NAME_iter_next(NAME_iter *it, KEY_T **key_out, VAL_T **val_out);`
- `void NAME_const_iter_init(NAME_const_iter *it, const NAME *map);`
- `bool NAME_const_iter_next(NAME_const_iter *it, const KEY_T **key_out, const VAL_T **val_out);`
- `NAME_err_t NAME_erase(NAME *map, KEY_T key);`
- `NAME_err_t NAME_reserve(NAME *map, size_t min_items);`
- `NAME_err_t NAME_shrink(NAME *map);`
- `NAME_err_t NAME_rehash(NAME *map, size_t new_capacity);`
- `const char *NAME_err_str(NAME_err_t err);`

### Initialization Notes

- Pass `0` or any value `< 16` to `NAME_init`; the map rounds up to the nearest supported capacity (≥16, power-of-two, multiple of 16). Values that overflow `size_t` during rounding return `_INVALID_ARGUMENT`.
- `NAME_reserve` grows capacity automatically. Use it when inserting large batches.

### Rehashing and Memory

`NAME_rehash(map, new_capacity)` reallocates storage; pass `0` to free everything. Capacity must be a power of two, at least 16, and a multiple of 16. `NAME_shrink` finds the smallest power of two ≥ current load.

## SIMD Acceleration

On x86/x86_64 with SSE2 support, control-byte scanning in lookup and insertion uses `_mm_*` intrinsics. The SIMD path is detected automatically (or disabled via `GRATE_DISABLE_SSE2`). Build with `-msse2` if your compiler requires explicit flags.

## License

This library is in the public domain. You can do anything you want with it. See the LICENSE file for details.
