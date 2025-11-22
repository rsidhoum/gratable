# Gratable Hash Table


Header-only [Swiss Table](https://abseil.io/about/design/swisstables) for C99.
Include `gratable.h` with a set of configuration macros to generate a map type tailored to your key/value domain.

```c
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

  my_map_iter it;
  my_map_iter_init(&it, &map);
  uint64_t *key;
  int *val;
  while (my_map_iter_next(&it, &key, &val)) {
    /* use *key and *val */
  }
  my_map_clean(&map);
  return 0;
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
- `NAME_err_t NAME_erase(NAME *map, KEY_T key);`
- `NAME_err_t NAME_reserve(NAME *map, size_t min_items);`
- `NAME_err_t NAME_shrink(NAME *map);`
- `NAME_err_t NAME_rehash(NAME *map, size_t new_capacity);`
- `const char *NAME_err_str(NAME_err_t err);`

### Initialization Notes

- Pass `0` or any value `< 16` to `NAME_init`; the map will round up to the nearest supported power of two (≥16, multiple of 16). Values that overflow `size_t` during rounding return `_INVALID_ARGUMENT`.
- `NAME_reserve` grows capacity automatically. Use it when inserting large batches.

### Rehashing and Memory

`NAME_rehash(map, new_capacity)` reallocates storage; pass `0` to free everything. Capacity must be a power of two, at least 16, and a multiple of 16. `NAME_shrink` finds the smallest power of two ≥ current load.

## SIMD Acceleration

On x86/x86_64 with SSE2 support, the control-byte scanning in lookup and insertion uses `_mm_*` intrinsics. The SIMD path is detected automatically (or disabled via `GRATE_DISABLE_SSE2`). No runtime dispatch is performed; build with `-msse2` if your compiler requires explicit flags.

## License

This library is in the public domain. You can do anything you want with them. See the LICENSE file for details.
