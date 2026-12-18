#ifndef QJS_JIT_ABI_H
#define QJS_JIT_ABI_H

#include <stdint.h>
#include <stddef.h>

/*
 * 64-bit Offset-Shifted NaN-boxed JSValue layout (JS_NAN_BOXING == 2):
 * - Immediate tags ( 0..+7): top16 = 0x0000..0x0007 (QJS_TAG_INT == 0 -> bare uint32!)
 * - Ref-counted tags (-7..-1): top16 = 0xFFF9..0xFFFF (payload = 48-bit pointer)
 * - IEEE-754 double: u64 + (0x0008ULL << 48), top16 in [0x0008 .. 0xFFF8]
 */
typedef uint64_t QjsJitVal;

typedef struct QjsJitProp {
    QjsJitVal value;
    uint64_t _pad; /* sizeof(JSProperty) == 16 on 64-bit */
} QjsJitProp;

#define QJS_FLOAT64_ADDEND_64   (0x0008ULL << 48)
#define QJS_PTR_MASK_64         0x0000FFFFFFFFFFFFULL
#define QJS_NAN_BITS            (0x7ff8000000000000ULL + QJS_FLOAT64_ADDEND_64)

#define QJS_TAG_FIRST           (-7)
#define QJS_TAG_BIG_INT         (-7)
#define QJS_TAG_SYMBOL          (-6)
#define QJS_TAG_STRING          (-5)
#define QJS_TAG_STRING_ROPE     (-4)
#define QJS_TAG_MODULE          (-3)
#define QJS_TAG_FUNCTION_BC     (-2)
#define QJS_TAG_OBJECT          (-1)
#define QJS_TAG_INT             0
#define QJS_TAG_BOOL            1
#define QJS_TAG_NULL            2
#define QJS_TAG_UNDEFINED       3
#define QJS_TAG_UNINITIALIZED   4
#define QJS_TAG_CATCH_OFFSET    5
#define QJS_TAG_EXCEPTION       6
#define QJS_TAG_SHORT_BIG_INT   7
#define QJS_TAG_FLOAT64         8

#define QJS_VAL_FALSE           (((uint64_t)QJS_TAG_BOOL << 48) | 0u)
#define QJS_VAL_TRUE            (((uint64_t)QJS_TAG_BOOL << 48) | 1u)
#define QJS_VAL_NULL            ((uint64_t)QJS_TAG_NULL << 48)
#define QJS_VAL_UNDEFINED       ((uint64_t)QJS_TAG_UNDEFINED << 48)
#define QJS_VAL_UNINITIALIZED   ((uint64_t)QJS_TAG_UNINITIALIZED << 48)
#define QJS_VAL_EXCEPTION       ((uint64_t)QJS_TAG_EXCEPTION << 48)

static inline int64_t qjs_val_tag(QjsJitVal v) {
    return (int64_t)v >> 48;
}

static inline int qjs_tag_is_f64(int64_t tag) {
    return (uint32_t)((int32_t)tag - QJS_TAG_FIRST) >= (uint32_t)(QJS_TAG_FLOAT64 - QJS_TAG_FIRST);
}

static inline int qjs_val_is_f64(QjsJitVal v) {
    return qjs_tag_is_f64(qjs_val_tag(v));
}

static inline int qjs_val_is_i32(QjsJitVal v) {
    return (v >> 48) == 0;
}

static inline int qjs_val_is_num(QjsJitVal v) {
    int64_t t = qjs_val_tag(v);
    return t == 0 || qjs_tag_is_f64(t);
}

static inline int qjs_val_is_obj(QjsJitVal v) {
    return qjs_val_tag(v) == QJS_TAG_OBJECT;
}

static inline int qjs_val_has_rc(QjsJitVal v) {
    return (uint32_t)((int32_t)qjs_val_tag(v) - QJS_TAG_FIRST) < (uint32_t)(-QJS_TAG_FIRST);
}

static inline int32_t qjs_val_i32(QjsJitVal v) {
    return (int32_t)v;
}

static inline void *qjs_val_ptr(QjsJitVal v) {
    return (void *)(uintptr_t)(v & QJS_PTR_MASK_64);
}

static inline double qjs_val_f64(QjsJitVal v) {
    union { uint64_t u; double d; } x;
    x.u = v - QJS_FLOAT64_ADDEND_64;
    return x.d;
}

static inline double qjs_val_to_f64(QjsJitVal v) {
    if (qjs_val_is_i32(v))
        return (double)(int32_t)v;
    return qjs_val_f64(v);
}

static inline QjsJitVal qjs_mk_val(int tag, uint32_t payload) {
    return ((uint64_t)(uint16_t)(int16_t)tag << 48) | payload;
}

static inline QjsJitVal qjs_mk_i32(int32_t x) {
    return (uint64_t)(uint32_t)x;
}

static inline QjsJitVal qjs_mk_bool(int b) {
    return ((uint64_t)QJS_TAG_BOOL << 48) | (uint32_t)(b ? 1u : 0u);
}

static inline QjsJitVal qjs_mk_ptr(int tag, void *ptr) {
    return ((uint64_t)(uint16_t)(int16_t)tag << 48) |
           ((uintptr_t)ptr & QJS_PTR_MASK_64);
}

static inline QjsJitVal qjs_mk_f64(double d) {
    union { double d; uint64_t u; } x;
    x.d = d;
    if ((x.u & 0x7fffffffffffffffULL) > 0x7ff0000000000000ULL)
        return QJS_NAN_BITS;
    return x.u + QJS_FLOAT64_ADDEND_64;
}

#define QJS_CLASS_ARRAY             2
#define QJS_CLASS_BYTECODE_FUNCTION 13
#define QJS_CLASS_UINT8_ARRAY       24
#define QJS_CLASS_INT32_ARRAY       27
#define QJS_CLASS_FLOAT32_ARRAY     32
#define QJS_CLASS_FLOAT64_ARRAY     33

/* Verified via _Static_assert in qjs_jit.h */
#define QJS_OFF_SF_PREV         0
#define QJS_OFF_SF_CUR_FUNC     8
#define QJS_OFF_SF_ARG_BUF      16
#define QJS_OFF_SF_VAR_BUF      24
#define QJS_OFF_SF_VAR_REFS     32
#define QJS_OFF_SF_CUR_PC       40
#define QJS_OFF_SF_VAR_REF_CNT  48
#define QJS_OFF_SF_ARG_CNT      50
#define QJS_OFF_SF_STRICT       52
#define QJS_OFF_SF_CUR_SP       56
#define QJS_OFF_SF_CUR_GC_OBJ   64
#define QJS_OFF_SF_JIT_RET      72
#define QJS_OFF_SF_JIT_THIS     80
#define QJS_OFF_SF_JIT_VREFS    88

#define QJS_OFF_VR_PVALUE       24  /* JSVarRef.pvalue */

#define QJS_OFF_REF_COUNT       (-4) /* JSMallocBlockHeader.ref_count before ptr */

#define QJS_OFF_OBJ_FLAGS2      16  /* byte containing fast_array (bit 4) */
#define QJS_OBJ_FAST_ARRAY_MASK (1u << 4)
#define QJS_OFF_OBJ_CLASS_ID    18  /* uint16_t class_id */
#define QJS_OFF_OBJ_SHAPE       24  /* JSShape *shape */
#define QJS_OFF_OBJ_PROP        32  /* JSProperty *prop */
#define QJS_OFF_OBJ_FUNC_BC     48  /* u.func.function_bytecode */
#define QJS_OFF_OBJ_ARRAY_PTR   56  /* u.array.u.ptr */
#define QJS_OFF_OBJ_ARRAY_COUNT 64  /* u.array.count */

#define QJS_OFF_BC_ARG_COUNT    56  /* uint16_t arg_count */
#define QJS_OFF_BC_VAR_COUNT    58  /* uint16_t var_count */
#define QJS_OFF_BC_REALM        72  /* JSContext *realm */
#define QJS_OFF_BC_CPOOL        80  /* JSValue *cpool */
#define QJS_OFF_BC_JIT_ENTRY    152 /* void *jit_entry */
#define QJS_OFF_BC_JIT_FLAGS    171 /* uint8_t jit_flags */

#define QJS_JIT_FLAG_FAST_CALL      (1u << 0)
#define QJS_JIT_FLAG_NEEDS_OBJ_THIS (1u << 1)
#define QJS_JIT_FLAG_LEAF_CALL      (1u << 2)

#define QJS_OFF_SHAPE_ID        16  /* uint64_t shape_id */

#define QJS_IC_SLOTS_JIT        4

typedef struct QjsJitIcEntry {
    uint64_t shape_id;
    uint64_t proto_epoch;
    void *holder;
    uint32_t prop_idx;
    uint32_t _pad;
} QjsJitIcEntry;

typedef struct QjsJitIc {
    QjsJitIcEntry entries[QJS_IC_SLOTS_JIT];
    uint32_t atom;
    uint32_t next_pc_off;
    uint8_t next_evict;
} QjsJitIc;

/* Patch symbol kinds emitted by gen_stencils.py */
typedef enum QjsPatchKind {
    QJS_PATCH_NEXT = 0,       /* PC32 to next stencil */
    QJS_PATCH_TARGET,         /* PC32 to branch target stencil */
    QJS_PATCH_IMM32_0,        /* 32-bit immediate #0 */
    QJS_PATCH_IMM32_1,        /* 32-bit immediate #1 */
    QJS_PATCH_IMM64_0,        /* 64-bit immediate #0 (pointer / shape_id / proto_epoch ptr) */
    QJS_PATCH_IMM64_1,        /* 64-bit immediate #1 */
    QJS_PATCH_HELPER_0,       /* 64-bit C helper function pointer #0 */
    QJS_PATCH_HELPER_1,       /* 64-bit C helper function pointer #1 */
} QjsPatchKind;

typedef enum QjsRelocType {
    QJS_RELOC_ABS64 = 1,          /* R_X86_64_64 */
    QJS_RELOC_PC32  = 2,          /* R_X86_64_PC32 / R_X86_64_PLT32 */
    QJS_RELOC_ABS32 = 3,          /* R_X86_64_32 / R_X86_64_32S */
    QJS_RELOC_AARCH64_JUMP26 = 4, /* R_AARCH64_JUMP26 / R_AARCH64_CALL26 */
    QJS_RELOC_AARCH64_MOVW_G0 = 5,/* R_AARCH64_MOVW_UABS_G0[_NC] */
    QJS_RELOC_AARCH64_MOVW_G1 = 6,/* R_AARCH64_MOVW_UABS_G1[_NC] */
    QJS_RELOC_AARCH64_MOVW_G2 = 7,/* R_AARCH64_MOVW_UABS_G2[_NC] */
    QJS_RELOC_AARCH64_MOVW_G3 = 8,/* R_AARCH64_MOVW_UABS_G3 */
} QjsRelocType;

typedef struct QjsStencilPatch {
    uint16_t offset;
    uint8_t kind;
    uint8_t reloc_type;
    int32_t addend;
} QjsStencilPatch;

typedef struct QjsStencilDesc {
    const uint8_t *code;
    uint16_t size;
    uint16_t fallthrough_size; /* size with trailing jmp _QJS_NEXT stripped (== size if none) */
    const QjsStencilPatch *patches;
    uint8_t patch_count;
} QjsStencilDesc;

/* Helper table indices */
enum QjsJitHelperId {
    QJS_H_FREE_VALUE = 0,
    QJS_H_ADD_SLOW,
    QJS_H_SUB_SLOW,
    QJS_H_MUL_SLOW,
    QJS_H_DIV_SLOW,
    QJS_H_MOD_SLOW,
    QJS_H_BIT_SHL_SLOW,
    QJS_H_BIT_SAR_SLOW,
    QJS_H_BIT_SHR_SLOW,
    QJS_H_BIT_AND_SLOW,
    QJS_H_BIT_OR_SLOW,
    QJS_H_BIT_XOR_SLOW,
    QJS_H_BIT_NOT_SLOW,
    QJS_H_NEG_SLOW,
    QJS_H_INC_SLOW,
    QJS_H_DEC_SLOW,
    QJS_H_LT_SLOW,
    QJS_H_LTE_SLOW,
    QJS_H_GT_SLOW,
    QJS_H_GTE_SLOW,
    QJS_H_EQ_SLOW,
    QJS_H_NEQ_SLOW,
    QJS_H_STRICT_EQ_SLOW,
    QJS_H_TO_BOOL_SLOW,
    QJS_H_GET_FIELD_SLOW,
    QJS_H_GET_FIELD2_SLOW,
    QJS_H_PUT_FIELD_SLOW,
    QJS_H_GET_ARRAY_EL_SLOW,
    QJS_H_PUT_ARRAY_EL_SLOW,
    QJS_H_GET_LENGTH_SLOW,
    QJS_H_CALL,
    QJS_H_CALL_METHOD,
    QJS_H_POLL_INTERRUPT,
    QJS_H_COUNT
};

#endif
