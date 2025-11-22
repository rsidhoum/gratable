#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define CAT_(a, b) a##b
#define CAT(a, b) CAT_(a, b)

#if defined(GRATE_DISABLE_SSE2)
#define GRATE__HAVE_SSE2 0
#elif defined(__SSE2__) && (defined(__GNUC__) || defined(__clang__) || defined(_MSC_VER))
#define GRATE__HAVE_SSE2 1
#include <immintrin.h>
#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#endif
#else
#define GRATE__HAVE_SSE2 0
#endif

#if GRATE__HAVE_SSE2
#if defined(_MSC_VER) && !defined(__clang__)
static inline unsigned CAT(NAME, _ctz32)(unsigned value) {
  unsigned long idx;
  _BitScanForward(&idx, value);
  return (unsigned)idx;
}
#define GRATE__CTZ32(x) CAT(NAME, _ctz32)(x)
#else
#define GRATE__CTZ32(x) ((unsigned)__builtin_ctz(x))
#endif
#endif

#define GRATE__CTRL_GROUP_SIZE 16

#define GRATE__CTRL_SENTINEL(map_ptr) ((map_ptr)->ctrl + (map_ptr)->capacity)

#define GRATE__WRITE_CTRL(map_ptr, slot_value, value_expr)                     \
  do {                                                                         \
    NAME *swiss_ctrl_map__ = (map_ptr);                                        \
    size_t swiss_ctrl_slot__ = (size_t)(slot_value);                           \
    uint8_t swiss_ctrl_value__ = (uint8_t)(value_expr);                        \
    swiss_ctrl_map__->ctrl[swiss_ctrl_slot__] = swiss_ctrl_value__;            \
    if (swiss_ctrl_slot__ < GRATE__CTRL_GROUP_SIZE) {                          \
      GRATE__CTRL_SENTINEL(swiss_ctrl_map__)[swiss_ctrl_slot__] =              \
          swiss_ctrl_value__;                                                  \
    }                                                                          \
  } while (0)

#ifndef NAME
#error "NAME macro must be defined before including this file"
#endif

#ifndef KEY_T
#error "KEY_T macro must be defined before including this file"
#endif

#ifndef VAL_T
#error "VAL_T macro must be defined before including this file"
#endif

#ifndef CMP_FN
#define CMP_FN(a, b) ((a) == (b))
#endif

#ifndef HASH_FN
static inline uint64_t CAT(NAME, _splitmix)(uint64_t x) {
  x += UINT64_C(0x9e3779b97f4a7c15);
  x = (x ^ (x >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
  x = (x ^ (x >> 27)) * UINT64_C(0x94d049bb133111eb);
  return x ^ (x >> 31);
}
#define HASH_FN(x) (CAT(NAME, _splitmix)((uint64_t)(x)))
#endif

#ifndef LOAD_FACTOR
#define LOAD_FACTOR 0.875f
#endif

typedef enum {
  CAT(NAME, _EMPTY_CTRL) = 0x80,
  CAT(NAME, _TOMB_CTRL) = 0xFE,
} CAT(NAME, _ctrl_t);

typedef struct {
  KEY_T key;
  VAL_T val;
} CAT(NAME, _entry);

typedef struct {
  CAT(NAME, _entry) *entries;
  uint8_t *ctrl;
  size_t capacity;
  size_t count;
} NAME;

typedef struct {
  NAME *map;
  size_t idx;
} CAT(NAME, _iter);

typedef struct {
  const NAME *map;
  size_t idx;
} CAT(NAME, _const_iter);

typedef enum {
  CAT(NAME, _OK) = 0,
  CAT(NAME, _ALLOC_ERROR),
  CAT(NAME, _INVALID_ARGUMENT),
  CAT(NAME, _NOT_FOUND),
} CAT(NAME, _err_t);

static inline const char *CAT(NAME, _err_str)(CAT(NAME, _err_t) err) {
  switch (err) {
  case CAT(NAME, _OK):
    return "OK";
  case CAT(NAME, _ALLOC_ERROR):
    return "Allocation error";
  case CAT(NAME, _INVALID_ARGUMENT):
    return "Invalid argument";
  case CAT(NAME, _NOT_FOUND):
    return "Not found";
  default:
    return "Unknown error";
  }
}

static inline CAT(NAME, _err_t)
    CAT(NAME, _init)(NAME *map, size_t initial_capacity);
static inline CAT(NAME, _err_t) CAT(NAME, _clean)(NAME *map);
static inline VAL_T *CAT(NAME, _get)(NAME *map, KEY_T key);
static inline const VAL_T *CAT(NAME, _const_get)(const NAME *map, KEY_T key);
static inline CAT(NAME, _err_t)
    CAT(NAME, _put)(NAME *map, KEY_T key, VAL_T val);
static inline size_t CAT(NAME, _size)(const NAME *map);
static inline size_t CAT(NAME, _capacity)(const NAME *map);
static inline void CAT(NAME, _iter_init)(CAT(NAME, _iter) *it, NAME *map);
static inline bool CAT(NAME, _iter_next)(CAT(NAME, _iter) *it, KEY_T **key_out,
                                         VAL_T **val_out);
static inline void CAT(NAME, _const_iter_init)(CAT(NAME, _const_iter) *it,
                                               const NAME *map);
static inline bool CAT(NAME, _const_iter_next)(CAT(NAME, _const_iter) *it,
                                               const KEY_T **key_out,
                                               const VAL_T **val_out);
static inline CAT(NAME, _err_t)
    CAT(NAME, _rehash)(NAME *map, size_t new_capacity);
static inline CAT(NAME, _err_t) CAT(NAME, _erase)(NAME *map, KEY_T key);
static inline CAT(NAME, _err_t)
    CAT(NAME, _reserve)(NAME *map, size_t min_items);
static inline CAT(NAME, _err_t) CAT(NAME, _shrink)(NAME *map);

#define GRATE__FINGERPRINT(hash_value, out_var)                                \
  do {                                                                         \
    uint64_t swiss_hash__ = (uint64_t)(hash_value);                            \
    uint8_t swiss_fp__ = (uint8_t)(swiss_hash__ & UINT64_C(0x7F));             \
    if (swiss_fp__ == 0) {                                                     \
      swiss_fp__ = 1;                                                          \
    }                                                                          \
    (out_var) = swiss_fp__;                                                    \
  } while (0)

#define GRATE__MASK(map_ptr) ((map_ptr)->capacity - 1)

#define GRATE__INDEX_FROM_HASH(hash_value, mask_value)                         \
  ((size_t)(((hash_value) >> 7) & (mask_value)))

#define GRATE__FIXED_POINT_SCALE UINT32_C(16777216)

static inline size_t CAT(NAME, _max_items_limit)(size_t swiss_capacity__) {
  if (swiss_capacity__ == 0) {
    return 0;
  }

  double swiss_load__ = (double)LOAD_FACTOR;
  if (!(swiss_load__ > 0.0 && swiss_load__ < 1.0)) {
    return swiss_capacity__ - 1;
  }

  double swiss_scaled__ =
      swiss_load__ * (double)GRATE__FIXED_POINT_SCALE;
  uint32_t swiss_numer__;
  if (swiss_scaled__ <= 0.0) {
    swiss_numer__ = 0;
  } else if (swiss_scaled__ >= (double)GRATE__FIXED_POINT_SCALE) {
    swiss_numer__ = GRATE__FIXED_POINT_SCALE - 1U;
  } else {
    swiss_numer__ = (uint32_t)swiss_scaled__;
    if (swiss_numer__ == GRATE__FIXED_POINT_SCALE) {
      --swiss_numer__;
    }
  }
  if (swiss_numer__ == 0) {
    swiss_numer__ = 1U;
  }

  size_t swiss_q__ =
      swiss_capacity__ / (size_t)GRATE__FIXED_POINT_SCALE;
  size_t swiss_r__ =
      swiss_capacity__ % (size_t)GRATE__FIXED_POINT_SCALE;

  size_t swiss_max_items__ = swiss_q__ * (size_t)swiss_numer__;
  swiss_max_items__ +=
      (swiss_r__ * (size_t)swiss_numer__) /
      (size_t)GRATE__FIXED_POINT_SCALE;

  if (swiss_max_items__ == 0) {
    swiss_max_items__ = 1;
  }
  if (swiss_max_items__ >= swiss_capacity__) {
    swiss_max_items__ = swiss_capacity__ - 1;
  }
  return swiss_max_items__;
}

#define GRATE__MAX_ITEMS(capacity_value, out_var)                              \
  do {                                                                         \
    (out_var) =                                                                \
        CAT(NAME, _max_items_limit)((size_t)(capacity_value));                 \
  } while (0)

#define GRATE__SET_CTRL_RANGE(ctrl_ptr, len_value, value_expr)                 \
  do {                                                                         \
    uint8_t *swiss_ctrl__ = (ctrl_ptr);                                        \
    size_t swiss_len__ = (size_t)(len_value);                                  \
    uint8_t swiss_value__ = (uint8_t)(value_expr);                             \
    for (size_t swiss_i__ = 0; swiss_i__ < swiss_len__; ++swiss_i__) {         \
      swiss_ctrl__[swiss_i__] = swiss_value__;                                 \
    }                                                                          \
  } while (0)

#if GRATE__HAVE_SSE2

#define GRATE__LOOKUP_SLOT(map_ptr, key_expr, hash_expr, fp_expr, out_var)     \
  do {                                                                         \
    NAME *swiss_map__ = (map_ptr);                                             \
    uint64_t swiss_hash__ = (uint64_t)(hash_expr);                             \
    uint8_t swiss_fp__ = (uint8_t)(fp_expr);                                   \
    KEY_T swiss_key__ = (key_expr);                                            \
    size_t swiss_mask__ = GRATE__MASK(swiss_map__);                            \
    size_t swiss_idx__ = GRATE__INDEX_FROM_HASH(swiss_hash__, swiss_mask__);   \
    size_t swiss_result__ = SIZE_MAX;                                          \
    size_t swiss_probe__ = 0;                                                  \
    int swiss_found__ = 0;                                                     \
    if (swiss_map__->capacity >= GRATE__CTRL_GROUP_SIZE) {                     \
      __m128i swiss_fp_vec__ = _mm_set1_epi8((char)swiss_fp__);                \
      __m128i swiss_empty_vec__ =                                               \
          _mm_set1_epi8((char)CAT(NAME, _EMPTY_CTRL));                         \
      while (swiss_probe__ < swiss_map__->capacity) {                          \
        size_t swiss_slot_base__ =                                             \
            (size_t)((swiss_idx__ + swiss_probe__) & swiss_mask__);            \
        const uint8_t *swiss_ctrl_ptr__ =                                      \
            swiss_map__->ctrl + swiss_slot_base__;                             \
        __m128i swiss_ctrl_chunk__ =                                           \
            _mm_loadu_si128((const __m128i *)swiss_ctrl_ptr__);                \
        unsigned swiss_empty_mask__ =                                          \
            (unsigned)_mm_movemask_epi8(                                       \
                _mm_cmpeq_epi8(swiss_ctrl_chunk__, swiss_empty_vec__));        \
        unsigned swiss_match_mask__ =                                          \
            (unsigned)_mm_movemask_epi8(                                       \
                _mm_cmpeq_epi8(swiss_ctrl_chunk__, swiss_fp_vec__));           \
        unsigned swiss_valid_mask__ = 0xFFFFU;                                 \
        unsigned swiss_first_empty_bit__ = 0U;                                 \
        if (swiss_empty_mask__) {                                              \
          swiss_first_empty_bit__ = GRATE__CTZ32(swiss_empty_mask__);          \
          if (swiss_first_empty_bit__ < GRATE__CTRL_GROUP_SIZE) {              \
            swiss_valid_mask__ =                                               \
                (unsigned)((1U << swiss_first_empty_bit__) - 1U);              \
          } else {                                                             \
            swiss_valid_mask__ = 0U;                                           \
          }                                                                    \
        }                                                                      \
        swiss_match_mask__ &= swiss_valid_mask__;                              \
        while (swiss_match_mask__) {                                           \
          unsigned swiss_bit__ = GRATE__CTZ32(swiss_match_mask__);             \
          size_t swiss_candidate__ =                                           \
              (swiss_slot_base__ + (size_t)swiss_bit__) & swiss_mask__;        \
          if (CMP_FN(swiss_map__->entries[swiss_candidate__].key,             \
                     swiss_key__)) {                                          \
            swiss_result__ = swiss_candidate__;                                \
            swiss_found__ = 1;                                                 \
            break;                                                             \
          }                                                                    \
          swiss_match_mask__ &= swiss_match_mask__ - 1U;                       \
        }                                                                      \
        if (swiss_found__) {                                                   \
          break;                                                               \
        }                                                                      \
        if (swiss_empty_mask__) {                                              \
          size_t swiss_step__ =                                                \
              (swiss_first_empty_bit__ < GRATE__CTRL_GROUP_SIZE)               \
                  ? (size_t)swiss_first_empty_bit__                            \
                  : (size_t)GRATE__CTRL_GROUP_SIZE;                            \
          swiss_probe__ += swiss_step__;                                       \
          break;                                                               \
        }                                                                      \
        swiss_probe__ += GRATE__CTRL_GROUP_SIZE;                               \
      }                                                                        \
    }                                                                          \
    if (!swiss_found__) {                                                      \
      for (; swiss_probe__ < swiss_map__->capacity; ++swiss_probe__) {         \
        size_t swiss_slot__ =                                                  \
            (size_t)((swiss_idx__ + swiss_probe__) & swiss_mask__);            \
        uint8_t swiss_ctrl__ = swiss_map__->ctrl[swiss_slot__];                \
        if (swiss_ctrl__ == CAT(NAME, _EMPTY_CTRL)) {                          \
          break;                                                               \
        }                                                                      \
        if (swiss_ctrl__ == swiss_fp__ &&                                      \
            CMP_FN(swiss_map__->entries[swiss_slot__].key, swiss_key__)) {     \
          swiss_result__ = swiss_slot__;                                       \
          break;                                                               \
        }                                                                      \
      }                                                                        \
    }                                                                          \
    (out_var) = swiss_result__;                                                \
  } while (0)

#define GRATE__FIND_INSERT_SLOT(map_ptr, hash_expr, fp_expr, out_var)          \
  do {                                                                         \
    NAME *swiss_map__ = (map_ptr);                                             \
    uint64_t swiss_hash__ = (uint64_t)(hash_expr);                             \
    (void)(fp_expr);                                                           \
    size_t swiss_mask__ = GRATE__MASK(swiss_map__);                            \
    size_t swiss_idx__ = GRATE__INDEX_FROM_HASH(swiss_hash__, swiss_mask__);   \
    size_t swiss_first_tomb__ = SIZE_MAX;                                      \
    size_t swiss_result__ = SIZE_MAX;                                          \
    size_t swiss_probe__ = 0;                                                  \
    if (swiss_map__->capacity >= GRATE__CTRL_GROUP_SIZE) {                     \
      __m128i swiss_empty_vec__ =                                              \
          _mm_set1_epi8((char)CAT(NAME, _EMPTY_CTRL));                         \
      __m128i swiss_tomb_vec__ =                                               \
          _mm_set1_epi8((char)CAT(NAME, _TOMB_CTRL));                          \
      while (swiss_probe__ < swiss_map__->capacity) {                          \
        size_t swiss_slot_base__ =                                             \
            (size_t)((swiss_idx__ + swiss_probe__) & swiss_mask__);            \
        const uint8_t *swiss_ctrl_ptr__ =                                      \
            swiss_map__->ctrl + swiss_slot_base__;                             \
        __m128i swiss_ctrl_chunk__ =                                           \
            _mm_loadu_si128((const __m128i *)swiss_ctrl_ptr__);                \
        unsigned swiss_empty_mask__ =                                          \
            (unsigned)_mm_movemask_epi8(                                       \
                _mm_cmpeq_epi8(swiss_ctrl_chunk__, swiss_empty_vec__));        \
        unsigned swiss_tomb_mask__ =                                           \
            (unsigned)_mm_movemask_epi8(                                       \
                _mm_cmpeq_epi8(swiss_ctrl_chunk__, swiss_tomb_vec__));         \
        unsigned swiss_valid_mask__ = 0xFFFFU;                                 \
        unsigned swiss_first_empty_bit__ = 0U;                                 \
        if (swiss_empty_mask__) {                                              \
          swiss_first_empty_bit__ = GRATE__CTZ32(swiss_empty_mask__);          \
          if (swiss_first_empty_bit__ < GRATE__CTRL_GROUP_SIZE) {              \
            swiss_valid_mask__ =                                               \
                (unsigned)((1U << swiss_first_empty_bit__) - 1U);              \
          } else {                                                             \
            swiss_valid_mask__ = 0U;                                           \
          }                                                                    \
        }                                                                      \
        if (swiss_first_tomb__ == SIZE_MAX) {                                  \
          unsigned swiss_tomb_candidates__ = swiss_tomb_mask__ &               \
                                             swiss_valid_mask__;               \
          if (swiss_tomb_candidates__) {                                       \
            unsigned swiss_first_tomb_bit__ =                                  \
                GRATE__CTZ32(swiss_tomb_candidates__);                         \
            swiss_first_tomb__ =                                               \
                (swiss_slot_base__ + (size_t)swiss_first_tomb_bit__) &         \
                swiss_mask__;                                                  \
          }                                                                    \
        }                                                                      \
        if (swiss_empty_mask__) {                                              \
          if (swiss_first_tomb__ != SIZE_MAX) {                                \
            swiss_result__ = swiss_first_tomb__;                               \
          } else {                                                             \
            swiss_result__ =                                                   \
                (swiss_slot_base__ + (size_t)swiss_first_empty_bit__) &        \
                swiss_mask__;                                                  \
          }                                                                    \
          break;                                                               \
        }                                                                      \
        if (swiss_first_tomb__ == SIZE_MAX && swiss_tomb_mask__) {             \
          unsigned swiss_first_tomb_bit__ = GRATE__CTZ32(swiss_tomb_mask__);   \
          swiss_first_tomb__ =                                                 \
              (swiss_slot_base__ + (size_t)swiss_first_tomb_bit__) &           \
              swiss_mask__;                                                    \
        }                                                                      \
        swiss_probe__ += GRATE__CTRL_GROUP_SIZE;                               \
      }                                                                        \
    }                                                                          \
    if (swiss_result__ == SIZE_MAX) {                                          \
      for (; swiss_probe__ < swiss_map__->capacity; ++swiss_probe__) {         \
        size_t swiss_slot__ =                                                  \
            (size_t)((swiss_idx__ + swiss_probe__) & swiss_mask__);            \
        uint8_t swiss_ctrl__ = swiss_map__->ctrl[swiss_slot__];                \
        if (swiss_ctrl__ == CAT(NAME, _EMPTY_CTRL)) {                          \
          if (swiss_first_tomb__ != SIZE_MAX) {                                \
            swiss_result__ = swiss_first_tomb__;                               \
          } else {                                                             \
            swiss_result__ = swiss_slot__;                                     \
          }                                                                    \
          break;                                                               \
        }                                                                      \
        if (swiss_ctrl__ == CAT(NAME, _TOMB_CTRL) &&                           \
            swiss_first_tomb__ == SIZE_MAX) {                                  \
          swiss_first_tomb__ = swiss_slot__;                                   \
        }                                                                      \
      }                                                                        \
    }                                                                          \
    if (swiss_result__ == SIZE_MAX && swiss_first_tomb__ != SIZE_MAX) {        \
      swiss_result__ = swiss_first_tomb__;                                     \
    }                                                                          \
    (out_var) = swiss_result__;                                                \
  } while (0)

#else /* GRATE__HAVE_SSE2 */

#define GRATE__LOOKUP_SLOT(map_ptr, key_expr, hash_expr, fp_expr, out_var)     \
  do {                                                                         \
    NAME *swiss_map__ = (map_ptr);                                             \
    uint64_t swiss_hash__ = (uint64_t)(hash_expr);                             \
    uint8_t swiss_fp__ = (uint8_t)(fp_expr);                                   \
    KEY_T swiss_key__ = (key_expr);                                            \
    size_t swiss_mask__ = GRATE__MASK(swiss_map__);                            \
    size_t swiss_idx__ = GRATE__INDEX_FROM_HASH(swiss_hash__, swiss_mask__);   \
    size_t swiss_result__ = SIZE_MAX;                                          \
    for (size_t swiss_probe__ = 0; swiss_probe__ < swiss_map__->capacity;      \
         ++swiss_probe__) {                                                    \
      size_t swiss_slot__ =                                                    \
          (size_t)((swiss_idx__ + swiss_probe__) & swiss_mask__);              \
      uint8_t swiss_ctrl__ = swiss_map__->ctrl[swiss_slot__];                  \
      if (swiss_ctrl__ == CAT(NAME, _EMPTY_CTRL)) {                            \
        break;                                                                 \
      }                                                                        \
      if (swiss_ctrl__ == swiss_fp__ &&                                        \
          CMP_FN(swiss_map__->key[swiss_slot__], swiss_key__)) {               \
        swiss_result__ = swiss_slot__;                                         \
        break;                                                                 \
      }                                                                        \
    }                                                                          \
    (out_var) = swiss_result__;                                                \
  } while (0)

#define GRATE__FIND_INSERT_SLOT(map_ptr, hash_expr, fp_expr, out_var)          \
  do {                                                                         \
    NAME *swiss_map__ = (map_ptr);                                             \
    uint64_t swiss_hash__ = (uint64_t)(hash_expr);                             \
    (void)(fp_expr);                                                           \
    size_t swiss_mask__ = GRATE__MASK(swiss_map__);                            \
    size_t swiss_idx__ = GRATE__INDEX_FROM_HASH(swiss_hash__, swiss_mask__);   \
    size_t swiss_first_tomb__ = SIZE_MAX;                                      \
    size_t swiss_result__ = SIZE_MAX;                                          \
    for (size_t swiss_probe__ = 0; swiss_probe__ < swiss_map__->capacity;      \
         ++swiss_probe__) {                                                    \
      size_t swiss_slot__ =                                                    \
          (size_t)((swiss_idx__ + swiss_probe__) & swiss_mask__);              \
      uint8_t swiss_ctrl__ = swiss_map__->ctrl[swiss_slot__];                  \
      if (swiss_ctrl__ == CAT(NAME, _EMPTY_CTRL)) {                            \
        if (swiss_first_tomb__ != SIZE_MAX) {                                  \
          swiss_result__ = swiss_first_tomb__;                                 \
        } else {                                                               \
          swiss_result__ = swiss_slot__;                                       \
        }                                                                      \
        break;                                                                 \
      }                                                                        \
      if (swiss_ctrl__ == CAT(NAME, _TOMB_CTRL) &&                             \
          swiss_first_tomb__ == SIZE_MAX) {                                    \
        swiss_first_tomb__ = swiss_slot__;                                     \
      }                                                                        \
    }                                                                          \
    if (swiss_result__ == SIZE_MAX && swiss_first_tomb__ != SIZE_MAX) {        \
      swiss_result__ = swiss_first_tomb__;                                     \
    }                                                                          \
    (out_var) = swiss_result__;                                                \
  } while (0)

#endif /* GRATE__HAVE_SSE2 */

#define GRATE__PLACE_ENTRY(map_ptr, slot_value, key_expr, val_expr, fp_expr)   \
  do {                                                                         \
    NAME *swiss_map__ = (map_ptr);                                             \
    size_t swiss_slot__ = (size_t)(slot_value);                                \
    swiss_map__->entries[swiss_slot__].key = (key_expr);                       \
    swiss_map__->entries[swiss_slot__].val = (val_expr);                       \
    GRATE__WRITE_CTRL(swiss_map__, swiss_slot__, (fp_expr));                   \
    ++swiss_map__->count;                                                      \
  } while (0)

#define GRATE__AVAILABLE_INSERT_SLOT(map_ptr, hash_expr, fp_expr, out_var)     \
  GRATE__FIND_INSERT_SLOT(map_ptr, hash_expr, fp_expr, out_var)

#define GRATE__MOVE_ENTRIES(map_ptr, old_entries_ptr, old_ctrl_ptr,            \
                            old_capacity_value)                                \
  do {                                                                         \
    CAT(NAME, _entry) *swiss_old_entries__ = (old_entries_ptr);                \
    uint8_t *swiss_old_ctrl__ = (old_ctrl_ptr);                                \
    size_t swiss_old_capacity__ = (size_t)(old_capacity_value);                \
    for (size_t swiss_i__ = 0; swiss_i__ < swiss_old_capacity__;               \
         ++swiss_i__) {                                                        \
      uint8_t swiss_ctrl__ = swiss_old_ctrl__[swiss_i__];                      \
      if (swiss_ctrl__ < CAT(NAME, _EMPTY_CTRL)) {                             \
        KEY_T swiss_key__ = swiss_old_entries__[swiss_i__].key;                \
        VAL_T swiss_val__ = swiss_old_entries__[swiss_i__].val;                \
        uint64_t swiss_entry_hash__ = (uint64_t)HASH_FN(swiss_key__);          \
        uint8_t swiss_entry_fp__;                                              \
        GRATE__FINGERPRINT(swiss_entry_hash__, swiss_entry_fp__);              \
        size_t swiss_entry_slot__;                                             \
        GRATE__AVAILABLE_INSERT_SLOT((map_ptr), swiss_entry_hash__,            \
                                     swiss_entry_fp__, swiss_entry_slot__);    \
        GRATE__PLACE_ENTRY((map_ptr), swiss_entry_slot__, swiss_key__,         \
                           swiss_val__, swiss_entry_fp__);                     \
      }                                                                        \
    }                                                                          \
  } while (0)

static inline CAT(NAME, _err_t)
    CAT(NAME, _init)(NAME *map, size_t initial_capacity) {
  if (!map) {
    return CAT(NAME, _INVALID_ARGUMENT);
  }
  if (!(LOAD_FACTOR > 0.0f && LOAD_FACTOR < 1.0f)) {
    return CAT(NAME, _INVALID_ARGUMENT);
  }
  if (initial_capacity < 16) {
    initial_capacity = 16;
  }
  if ((initial_capacity & (initial_capacity - 1)) != 0) {
    size_t swiss_original_capacity__ = initial_capacity;
    --initial_capacity;
    initial_capacity |= initial_capacity >> 1;
    initial_capacity |= initial_capacity >> 2;
    initial_capacity |= initial_capacity >> 4;
    initial_capacity |= initial_capacity >> 8;
    initial_capacity |= initial_capacity >> 16;
#if SIZE_MAX > UINT32_MAX
    initial_capacity |= initial_capacity >> 32;
#endif
    ++initial_capacity;
    if (initial_capacity < swiss_original_capacity__) {
      return CAT(NAME, _INVALID_ARGUMENT);
    }
  }
  if ((initial_capacity & (size_t)0x0F) != 0) {
    return CAT(NAME, _INVALID_ARGUMENT);
  }

  memset(map, 0, sizeof(NAME));

  map->entries = (CAT(NAME, _entry) *)calloc(initial_capacity,
                                             sizeof(*map->entries));
  map->ctrl = (uint8_t *)malloc((initial_capacity + GRATE__CTRL_GROUP_SIZE) *
                                sizeof(uint8_t));
  map->capacity = initial_capacity;
  if (!map->entries || !map->ctrl) {
    free(map->entries);
    free(map->ctrl);
    memset(map, 0, sizeof(NAME));
    return CAT(NAME, _ALLOC_ERROR);
  }

  GRATE__SET_CTRL_RANGE(map->ctrl,
                        map->capacity + GRATE__CTRL_GROUP_SIZE,
                        CAT(NAME, _EMPTY_CTRL));
  return CAT(NAME, _OK);
}

static inline CAT(NAME, _err_t) CAT(NAME, _clean)(NAME *map) {
  if (!map) {
    return CAT(NAME, _INVALID_ARGUMENT);
  }

  free(map->entries);
  free(map->ctrl);
  memset(map, 0, sizeof(NAME));
  return CAT(NAME, _OK);
}

static inline size_t CAT(NAME, _size)(const NAME *map) {
  return map ? map->count : 0U;
}

static inline size_t CAT(NAME, _capacity)(const NAME *map) {
  return (map && map->capacity >= 16) ? map->capacity : 0U;
}

#if GRATE__HAVE_SSE2
#define GRATE__FIND_NEXT_OCCUPIED(map_ptr, start_value, slot_ptr, found_ptr)   \
  do {                                                                         \
    const NAME *swiss_fno_map__ = (const NAME *)(map_ptr);                     \
    size_t *swiss_fno_slot_ptr__ = (slot_ptr);                                 \
    bool *swiss_fno_found_ptr__ = (found_ptr);                                 \
    size_t swiss_fno_idx__ = (size_t)(start_value);                            \
    if (!swiss_fno_map__ || !swiss_fno_slot_ptr__ || !swiss_fno_found_ptr__) { \
      if (swiss_fno_slot_ptr__) {                                              \
        *swiss_fno_slot_ptr__ = 0U;                                            \
      }                                                                        \
      if (swiss_fno_found_ptr__) {                                             \
        *swiss_fno_found_ptr__ = false;                                        \
      }                                                                        \
    } else {                                                                   \
      size_t swiss_fno_capacity__ = swiss_fno_map__->capacity;                 \
      bool swiss_fno_found__ = false;                                          \
      if (swiss_fno_capacity__ == 0 || swiss_fno_idx__ >= swiss_fno_capacity__) { \
        *swiss_fno_slot_ptr__ = swiss_fno_capacity__;                          \
        *swiss_fno_found_ptr__ = false;                                        \
      } else {                                                                 \
        size_t swiss_fno_group__ =                                             \
            swiss_fno_idx__ & ~(size_t)(GRATE__CTRL_GROUP_SIZE - 1);           \
        size_t swiss_fno_skip__ =                                              \
            swiss_fno_idx__ & (GRATE__CTRL_GROUP_SIZE - 1);                    \
        const __m128i swiss_fno_zero__ = _mm_setzero_si128();                  \
        while (swiss_fno_group__ + GRATE__CTRL_GROUP_SIZE <=                   \
               swiss_fno_capacity__) {                                         \
          __m128i swiss_fno_ctrl_chunk__ =                                     \
              _mm_loadu_si128((const __m128i *)(swiss_fno_map__->ctrl +        \
                                                swiss_fno_group__));           \
          unsigned swiss_fno_negative_mask__ =                                 \
              (unsigned)_mm_movemask_epi8(                                     \
                  _mm_cmplt_epi8(swiss_fno_ctrl_chunk__, swiss_fno_zero__));   \
          unsigned swiss_fno_occupied_mask__ =                                 \
              (~swiss_fno_negative_mask__) & 0xFFFFU;                          \
          if (swiss_fno_skip__) {                                              \
            unsigned swiss_fno_skip_mask__ =                                   \
                (unsigned)((1U << swiss_fno_skip__) - 1U);                     \
            swiss_fno_occupied_mask__ &= ~swiss_fno_skip_mask__;               \
            swiss_fno_skip__ = 0;                                              \
          }                                                                    \
          if (swiss_fno_occupied_mask__) {                                     \
            size_t swiss_fno_bit__ =                                           \
                (size_t)GRATE__CTZ32(swiss_fno_occupied_mask__);               \
            swiss_fno_idx__ = swiss_fno_group__ + swiss_fno_bit__;             \
            swiss_fno_found__ = true;                                          \
            break;                                                             \
          }                                                                    \
          swiss_fno_group__ += GRATE__CTRL_GROUP_SIZE;                         \
        }                                                                      \
        if (!swiss_fno_found__) {                                              \
          swiss_fno_idx__ = (swiss_fno_group__ > swiss_fno_capacity__)         \
                                ? swiss_fno_capacity__                         \
                                : swiss_fno_group__;                           \
        }                                                                      \
        if (!swiss_fno_found__) {                                              \
          while (swiss_fno_idx__ < swiss_fno_capacity__) {                     \
            if (swiss_fno_map__->ctrl[swiss_fno_idx__] <                       \
                CAT(NAME, _EMPTY_CTRL)) {                                      \
              swiss_fno_found__ = true;                                        \
              break;                                                           \
            }                                                                  \
            ++swiss_fno_idx__;                                                 \
          }                                                                    \
        }                                                                      \
        *swiss_fno_slot_ptr__ =                                                \
            swiss_fno_found__ ? swiss_fno_idx__ : swiss_fno_capacity__;        \
        *swiss_fno_found_ptr__ = swiss_fno_found__;                            \
      }                                                                        \
    }                                                                          \
  } while (0)
#else
#define GRATE__FIND_NEXT_OCCUPIED(map_ptr, start_value, slot_ptr, found_ptr)   \
  do {                                                                         \
    const NAME *swiss_fno_map__ = (const NAME *)(map_ptr);                     \
    size_t *swiss_fno_slot_ptr__ = (slot_ptr);                                 \
    bool *swiss_fno_found_ptr__ = (found_ptr);                                 \
    size_t swiss_fno_idx__ = (size_t)(start_value);                            \
    if (!swiss_fno_map__ || !swiss_fno_slot_ptr__ || !swiss_fno_found_ptr__) { \
      if (swiss_fno_slot_ptr__) {                                              \
        *swiss_fno_slot_ptr__ = 0U;                                            \
      }                                                                        \
      if (swiss_fno_found_ptr__) {                                             \
        *swiss_fno_found_ptr__ = false;                                        \
      }                                                                        \
    } else {                                                                   \
      size_t swiss_fno_capacity__ = swiss_fno_map__->capacity;                 \
      if (swiss_fno_capacity__ == 0 || swiss_fno_idx__ >= swiss_fno_capacity__) { \
        *swiss_fno_slot_ptr__ = swiss_fno_capacity__;                          \
        *swiss_fno_found_ptr__ = false;                                        \
      } else {                                                                 \
        bool swiss_fno_found__ = false;                                        \
        while (swiss_fno_idx__ < swiss_fno_capacity__) {                       \
          if (swiss_fno_map__->ctrl[swiss_fno_idx__] <                         \
              CAT(NAME, _EMPTY_CTRL)) {                                        \
            swiss_fno_found__ = true;                                          \
            break;                                                             \
          }                                                                    \
          ++swiss_fno_idx__;                                                   \
        }                                                                      \
        *swiss_fno_slot_ptr__ =                                                \
            swiss_fno_found__ ? swiss_fno_idx__ : swiss_fno_capacity__;        \
        *swiss_fno_found_ptr__ = swiss_fno_found__;                            \
      }                                                                        \
    }                                                                          \
  } while (0)
#endif

static inline void CAT(NAME, _iter_init)(CAT(NAME, _iter) *it, NAME *map) {
  if (!it) {
    return;
  }
  it->map = map;
  it->idx = 0;
}

static inline bool CAT(NAME, _iter_next)(CAT(NAME, _iter) *it, KEY_T **key_out,
                                         VAL_T **val_out) {
  if (!it || !it->map) {
    return false;
  }
  NAME *map = it->map;
  if (map->capacity == 0) {
    return false;
  }
  size_t slot;
  bool found;
  GRATE__FIND_NEXT_OCCUPIED(map, it->idx, &slot, &found);
  if (!found) {
    it->idx = map->capacity;
    return false;
  }
  if (key_out) {
    *key_out = &map->entries[slot].key;
  }
  if (val_out) {
    *val_out = &map->entries[slot].val;
  }
  it->idx = slot + 1;
  return true;
}

static inline void CAT(NAME, _const_iter_init)(CAT(NAME, _const_iter) *it,
                                               const NAME *map) {
  if (!it) {
    return;
  }
  it->map = map;
  it->idx = 0;
}

static inline bool
    CAT(NAME, _const_iter_next)(CAT(NAME, _const_iter) *it,
                                const KEY_T **key_out,
                                const VAL_T **val_out) {
  if (!it || !it->map) {
    return false;
  }
  const NAME *map = it->map;
  if (map->capacity == 0) {
    return false;
  }
  size_t slot;
  bool found;
  GRATE__FIND_NEXT_OCCUPIED(map, it->idx, &slot, &found);
  if (!found) {
    it->idx = map->capacity;
    return false;
  }
  if (key_out) {
    *key_out = &map->entries[slot].key;
  }
  if (val_out) {
    *val_out = &map->entries[slot].val;
  }
  it->idx = slot + 1;
  return true;
}

static inline const VAL_T *CAT(NAME, _const_get)(const NAME *map, KEY_T key) {
  if (!map || map->capacity == 0) {
    return NULL;
  }
  uint64_t hash = HASH_FN(key);
  uint8_t fp;
  GRATE__FINGERPRINT(hash, fp);
  size_t idx;
  GRATE__LOOKUP_SLOT((NAME *)map, key, hash, fp, idx);
  if (idx == SIZE_MAX) {
    return NULL;
  }
  return &map->entries[idx].val;
}

static inline VAL_T *CAT(NAME, _get)(NAME *map, KEY_T key) {
  return (VAL_T *)CAT(NAME, _const_get)((const NAME *)map, key);
}

static inline CAT(NAME, _err_t)
    CAT(NAME, _put)(NAME *map, KEY_T key, VAL_T val) {
  if (!map) {
    return CAT(NAME, _INVALID_ARGUMENT);
  }
  if (map->capacity != 0 && map->capacity < 16) {
    return CAT(NAME, _INVALID_ARGUMENT);
  }

  if (map->count == SIZE_MAX) {
    return CAT(NAME, _ALLOC_ERROR);
  }

  CAT(NAME, _err_t) reserve_err = CAT(NAME, _reserve)(map, map->count + 1);
  if (reserve_err) {
    return reserve_err;
  }

  uint64_t hash = HASH_FN(key);
  uint8_t fp;
  GRATE__FINGERPRINT(hash, fp);
  size_t idx;
  GRATE__LOOKUP_SLOT(map, key, hash, fp, idx);
  if (idx != SIZE_MAX) {
    map->entries[idx].val = val;
    return CAT(NAME, _OK);
  }

  size_t slot;
  GRATE__AVAILABLE_INSERT_SLOT(map, hash, fp, slot);
  if (slot == SIZE_MAX) {
    return CAT(NAME, _ALLOC_ERROR);
  }

  GRATE__PLACE_ENTRY(map, slot, key, val, fp);
  return CAT(NAME, _OK);
}

static inline CAT(NAME, _err_t)
    CAT(NAME, _reserve)(NAME *map, size_t min_items) {
  if (!map) {
    return CAT(NAME, _INVALID_ARGUMENT);
  }

  if (min_items == 0) {
    if (map->capacity == 0 && (map->entries != NULL || map->ctrl != NULL ||
                               map->count != 0)) {
      return CAT(NAME, _INVALID_ARGUMENT);
    }
    return CAT(NAME, _OK);
  }

  if (map->capacity == 0) {
    if (map->entries != NULL || map->ctrl != NULL ||
        map->count != 0) {
      return CAT(NAME, _INVALID_ARGUMENT);
    }
    size_t new_capacity = 16;
    for (;;) {
      size_t max_items;
      GRATE__MAX_ITEMS(new_capacity, max_items);
      if (min_items <= max_items) {
        break;
      }
      if (new_capacity > (SIZE_MAX >> 1)) {
        return CAT(NAME, _ALLOC_ERROR);
      }
      new_capacity <<= 1;
    }
    return CAT(NAME, _rehash)(map, new_capacity);
  }

  if (map->capacity < 16) {
    return CAT(NAME, _INVALID_ARGUMENT);
  }

  size_t current_max;
  GRATE__MAX_ITEMS(map->capacity, current_max);
  if (min_items <= current_max) {
    return CAT(NAME, _OK);
  }

  size_t new_capacity = map->capacity;
  for (;;) {
    size_t max_items;
    GRATE__MAX_ITEMS(new_capacity, max_items);
    if (min_items <= max_items) {
      break;
    }
    if (new_capacity > (SIZE_MAX >> 1)) {
      return CAT(NAME, _ALLOC_ERROR);
    }
    new_capacity <<= 1;
  }

  return CAT(NAME, _rehash)(map, new_capacity);
}

static inline CAT(NAME, _err_t) CAT(NAME, _shrink)(NAME *map) {
  if (!map) {
    return CAT(NAME, _INVALID_ARGUMENT);
  }
  if (map->capacity == 0) {
    if (map->count != 0 || map->entries != NULL || map->ctrl != NULL) {
      return CAT(NAME, _INVALID_ARGUMENT);
    }
    return CAT(NAME, _OK);
  }
  if (map->capacity < 16) {
    return CAT(NAME, _INVALID_ARGUMENT);
  }
  if (map->count == 0) {
    return CAT(NAME, _rehash)(map, 0);
  }

  size_t new_capacity = 16;
  for (;;) {
    size_t max_items;
    GRATE__MAX_ITEMS(new_capacity, max_items);
    if (map->count <= max_items) {
      break;
    }
    if (new_capacity > (SIZE_MAX >> 1)) {
      return CAT(NAME, _ALLOC_ERROR);
    }
    new_capacity <<= 1;
  }

  if (new_capacity >= map->capacity) {
    return CAT(NAME, _OK);
  }

  return CAT(NAME, _rehash)(map, new_capacity);
}

static inline CAT(NAME, _err_t) CAT(NAME, _erase)(NAME *map, KEY_T key) {
  if (!map) {
    return CAT(NAME, _INVALID_ARGUMENT);
  }
  if (map->capacity == 0) {
    return CAT(NAME, _NOT_FOUND);
  }

  uint64_t hash = HASH_FN(key);
  uint8_t fp;
  GRATE__FINGERPRINT(hash, fp);
  size_t idx;
  GRATE__LOOKUP_SLOT(map, key, hash, fp, idx);
  if (idx == SIZE_MAX) {
    return CAT(NAME, _NOT_FOUND);
  }

  GRATE__WRITE_CTRL(map, idx, CAT(NAME, _TOMB_CTRL));
  --map->count;
  return CAT(NAME, _OK);
}

static inline CAT(NAME, _err_t)
    CAT(NAME, _rehash)(NAME *map, size_t new_capacity) {
  if (!map) {
    return CAT(NAME, _INVALID_ARGUMENT);
  }
  if (!(LOAD_FACTOR > 0.0f && LOAD_FACTOR < 1.0f)) {
    return CAT(NAME, _INVALID_ARGUMENT);
  }
  if (new_capacity != 0) {
    if (new_capacity < 16) {
      return CAT(NAME, _INVALID_ARGUMENT);
    }
    if ((new_capacity & (new_capacity - 1)) != 0) {
      return CAT(NAME, _INVALID_ARGUMENT);
    }
    if ((new_capacity & (size_t)0x0F) != 0) {
      return CAT(NAME, _INVALID_ARGUMENT);
    }
    if (new_capacity == map->capacity) {
      return CAT(NAME, _INVALID_ARGUMENT);
    }
    size_t max_items;
    GRATE__MAX_ITEMS(new_capacity, max_items);
    if (map->count > max_items) {
      return CAT(NAME, _INVALID_ARGUMENT);
    }
  }

  CAT(NAME, _entry) *old_entries = map->entries;
  uint8_t *old_ctrl = map->ctrl;
  size_t old_capacity = map->capacity;

  if (new_capacity == 0) {
    free(old_entries);
    free(old_ctrl);
    map->entries = NULL;
    map->ctrl = NULL;
    map->capacity = 0;
    map->count = 0;
    return CAT(NAME, _OK);
  }

  CAT(NAME, _entry) *new_entries =
      (CAT(NAME, _entry) *)calloc(new_capacity, sizeof(*new_entries));
  uint8_t *new_ctrl =
      (uint8_t *)malloc((new_capacity + GRATE__CTRL_GROUP_SIZE) *
                        sizeof(uint8_t));

  if (!new_entries || !new_ctrl) {
    free(new_entries);
    free(new_ctrl);
    return CAT(NAME, _ALLOC_ERROR);
  }

  GRATE__SET_CTRL_RANGE(new_ctrl, new_capacity + GRATE__CTRL_GROUP_SIZE,
                        CAT(NAME, _EMPTY_CTRL));

  map->entries = new_entries;
  map->ctrl = new_ctrl;
  map->capacity = new_capacity;
  map->count = 0;

  if (old_entries && old_ctrl) {
    GRATE__MOVE_ENTRIES(map, old_entries, old_ctrl, old_capacity);
    free(old_entries);
    free(old_ctrl);
  }

  return CAT(NAME, _OK);
}

#ifdef GRATE__CTZ32
#undef GRATE__CTZ32
#endif
#undef GRATE__CTRL_GROUP_SIZE
#undef GRATE__HAVE_SSE2
#undef GRATE__MOVE_ENTRIES
#undef GRATE__AVAILABLE_INSERT_SLOT
#undef GRATE__PLACE_ENTRY
#undef GRATE__FIND_INSERT_SLOT
#undef GRATE__LOOKUP_SLOT
#undef GRATE__FIND_NEXT_OCCUPIED
#undef GRATE__WRITE_CTRL
#undef GRATE__CTRL_SENTINEL
#undef GRATE__SET_CTRL_RANGE
#undef GRATE__FIXED_POINT_SCALE
#undef GRATE__MAX_ITEMS
#undef GRATE__INDEX_FROM_HASH
#undef GRATE__MASK
#undef GRATE__FINGERPRINT
#undef CAT
#undef CAT_
#undef NAME
#undef KEY_T
#undef VAL_T
#undef CMP_FN
#undef HASH_FN
#undef LOAD_FACTOR
