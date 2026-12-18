/*
 * Copy-and-Patch JIT Stencils for QuickJS-NG (x86_64, Clang 21 preserve_none + musttail).
 * Compiled AOT by scripts/gen_stencils.py -> qjs_stencils_x86_64.h.
 */
#include "qjs_jit_abi.h"

#define STENCIL_CC    __attribute__((preserve_none))
#define ALWAYS_INLINE __attribute__((always_inline)) static inline
#define LIKELY(x)   __builtin_expect(!!(x), 1)
#define UNLIKELY(x) __builtin_expect(!!(x), 0)
#define MUSTTAIL    __attribute__((musttail))

#define STENCIL_ARGS \
    void *ctx, void *sf, QjsJitVal *sp, QjsJitVal *vars, QjsJitVal *args, QjsJitVal *cpool, \
    QjsJitVal tos, QjsJitVal rloc0, QjsJitVal rloc1

extern int64_t STENCIL_CC _QJS_NEXT(STENCIL_ARGS);
extern int64_t STENCIL_CC _QJS_TARGET(STENCIL_ARGS);

extern char _QJS_IMM32_0[];
extern char _QJS_IMM32_1[];
extern char _QJS_IMM64_0[];
extern char _QJS_IMM64_1[];
extern char _QJS_HELPER_0[];
extern char _QJS_HELPER_1[];

#if defined(__aarch64__)
#define AARCH64_IMM16(sym) __extension__ ({ \
    uint64_t _r; \
    __asm__( \
        "movz %0, #:abs_g0_nc:" #sym \
        : "=r"(_r) \
    ); \
    (uint32_t)_r; \
})
#define AARCH64_IMM32(sym) __extension__ ({ \
    uint64_t _r; \
    __asm__( \
        "movz %0, #:abs_g0_nc:" #sym "\n\t" \
        "movk %0, #:abs_g1_nc:" #sym \
        : "=r"(_r) \
    ); \
    (int32_t)_r; \
})
#define AARCH64_SYM64(sym) __extension__ ({ \
    uintptr_t _r; \
    __asm__( \
        "movz %0, #:abs_g0_nc:" #sym "\n\t" \
        "movk %0, #:abs_g1_nc:" #sym "\n\t" \
        "movk %0, #:abs_g2_nc:" #sym "\n\t" \
        "movk %0, #:abs_g3:" #sym \
        : "=r"(_r) \
    ); \
    _r; \
})
#define uimm16_0()  AARCH64_IMM16(_QJS_IMM32_0)
#define uimm16_1()  AARCH64_IMM16(_QJS_IMM32_1)
#define imm32_0()   AARCH64_IMM32(_QJS_IMM32_0)
#define imm32_1()   AARCH64_IMM32(_QJS_IMM32_1)
#define IMM64_0()   AARCH64_SYM64(_QJS_IMM64_0)
#define IMM64_1()   AARCH64_SYM64(_QJS_IMM64_1)
#define HELPER_0(T) ((T)AARCH64_SYM64(_QJS_HELPER_0))
#define HELPER_1(T) ((T)AARCH64_SYM64(_QJS_HELPER_1))
#else
static inline uint32_t uimm16_0(void) { return (uint32_t)(uintptr_t)_QJS_IMM32_0; }
static inline uint32_t uimm16_1(void) { return (uint32_t)(uintptr_t)_QJS_IMM32_1; }
static inline int32_t imm32_0(void) { return (int32_t)(uintptr_t)_QJS_IMM32_0; }
static inline int32_t imm32_1(void) { return (int32_t)(uintptr_t)_QJS_IMM32_1; }

static inline uintptr_t sym64(void *sym) {
    uintptr_t r;
    __asm__("movabs %1, %0" : "=r"(r) : "i"(sym));
    return r;
}

#define IMM64_0()   sym64(_QJS_IMM64_0)
#define IMM64_1()   sym64(_QJS_IMM64_1)
#define HELPER_0(T) ((T)sym64(_QJS_HELPER_0))
#define HELPER_1(T) ((T)sym64(_QJS_HELPER_1))
#endif

#define NEXT()      MUSTTAIL return _QJS_NEXT(ctx, sf, sp, vars, args, cpool, tos, rloc0, rloc1)
#define TARGET()    MUSTTAIL return _QJS_TARGET(ctx, sf, sp, vars, args, cpool, tos, rloc0, rloc1)
#define NEXT_TOS(v) MUSTTAIL return _QJS_NEXT(ctx, sf, sp, vars, args, cpool, (v), rloc0, rloc1)
#define NEXT_TOS_I32(x) MUSTTAIL return _QJS_NEXT(ctx, sf, sp, vars, args, cpool, qjs_mk_i32(x), rloc0, rloc1)
#define NEXT_TOS_F64(x) MUSTTAIL return _QJS_NEXT(ctx, sf, sp, vars, args, cpool, qjs_mk_f64(x), rloc0, rloc1)
#define NEXT_TOS_RAW(u, t) MUSTTAIL return _QJS_NEXT(ctx, sf, sp, vars, args, cpool, ((t) == QJS_TAG_FLOAT64 ? ((uint64_t)(u) + QJS_FLOAT64_ADDEND_64) : qjs_mk_val((int)(t), (uint32_t)(u))), rloc0, rloc1)
#define TOS_VAL()   (tos)
#define FLUSH_TOS() do { *sp++ = tos; } while (0)

#define SF_PREV(sf)         (*(void **)((uint8_t *)(sf) + QJS_OFF_SF_PREV))
#define SF_CUR_FUNC(sf)     (*(QjsJitVal *)((uint8_t *)(sf) + QJS_OFF_SF_CUR_FUNC))
#define SF_ARG_BUF(sf)      (*(QjsJitVal **)((uint8_t *)(sf) + QJS_OFF_SF_ARG_BUF))
#define SF_VAR_BUF(sf)      (*(QjsJitVal **)((uint8_t *)(sf) + QJS_OFF_SF_VAR_BUF))
#define SF_VAR_REFS(sf)     (*(void ***)((uint8_t *)(sf) + QJS_OFF_SF_VAR_REFS))
#define SF_CUR_PC(sf)       (*(void **)((uint8_t *)(sf) + QJS_OFF_SF_CUR_PC))
#define SF_VAR_REF_CNT(sf)  (*(uint16_t *)((uint8_t *)(sf) + QJS_OFF_SF_VAR_REF_CNT))
#define SF_ARG_CNT(sf)      (*(uint16_t *)((uint8_t *)(sf) + QJS_OFF_SF_ARG_CNT))
#define SF_FLAGS_U16(sf)    (*(uint16_t *)((uint8_t *)(sf) + QJS_OFF_SF_STRICT))
#define SF_CUR_SP(sf)       (*(QjsJitVal **)((uint8_t *)(sf) + QJS_OFF_SF_CUR_SP))
#define SF_CUR_GC_OBJ(sf)   (*(void **)((uint8_t *)(sf) + QJS_OFF_SF_CUR_GC_OBJ))
#define SF_JIT_RET(sf)      (*(QjsJitVal *)((uint8_t *)(sf) + QJS_OFF_SF_JIT_RET))
#define SF_JIT_THIS(sf)     (*(QjsJitVal *)((uint8_t *)(sf) + QJS_OFF_SF_JIT_THIS))
#define SF_JIT_VREFS(sf)    (*(void ***)((uint8_t *)(sf) + QJS_OFF_SF_JIT_VREFS))
#define VR_PVALUE(vr)       (*(QjsJitVal **)((uint8_t *)(vr) + QJS_OFF_VR_PVALUE))

#define OBJ_FLAGS2(p)       (*(uint8_t *)((uint8_t *)(p) + QJS_OFF_OBJ_FLAGS2))
#define OBJ_CLASS_ID(p)     (*(uint16_t *)((uint8_t *)(p) + QJS_OFF_OBJ_CLASS_ID))
#define OBJ_SHAPE(p)        (*(void **)((uint8_t *)(p) + QJS_OFF_OBJ_SHAPE))
#define OBJ_PROP(p)         (*(QjsJitProp **)((uint8_t *)(p) + QJS_OFF_OBJ_PROP))
#define OBJ_FUNC_BC(p)      (*(void **)((uint8_t *)(p) + QJS_OFF_OBJ_FUNC_BC))
#define OBJ_ARRAY_PTR(p)    (*(void **)((uint8_t *)(p) + QJS_OFF_OBJ_ARRAY_PTR))
#define OBJ_ARRAY_COUNT(p)  (*(uint32_t *)((uint8_t *)(p) + QJS_OFF_OBJ_ARRAY_COUNT))
#define SHAPE_ID(sh)        (*(uint64_t *)((uint8_t *)(sh) + QJS_OFF_SHAPE_ID))

#define BC_ARG_COUNT(bc)    (*(uint16_t *)((uint8_t *)(bc) + QJS_OFF_BC_ARG_COUNT))
#define BC_VAR_COUNT(bc)    (*(uint16_t *)((uint8_t *)(bc) + QJS_OFF_BC_VAR_COUNT))
#define BC_REALM(bc)        (*(void **)((uint8_t *)(bc) + QJS_OFF_BC_REALM))
#define BC_CPOOL(bc)        (*(QjsJitVal **)((uint8_t *)(bc) + QJS_OFF_BC_CPOOL))
#define BC_JIT_ENTRY(bc)    (*(void **)((uint8_t *)(bc) + QJS_OFF_BC_JIT_ENTRY))
#define BC_JIT_FLAGS(bc)    (*(uint8_t *)((uint8_t *)(bc) + QJS_OFF_BC_JIT_FLAGS))

typedef int64_t (STENCIL_CC *LeafEntryFn)(STENCIL_ARGS);

typedef void (*FreeValFn)(void *ctx, QjsJitVal v);
typedef int (*BinarySlowFn)(void *ctx, void *sf, QjsJitVal *sp, uint32_t pc_off);
typedef int (*UnarySlowFn)(void *ctx, void *sf, QjsJitVal *sp, uint32_t pc_off);
typedef int (*ToBoolSlowFn)(void *ctx, QjsJitVal v);
typedef int (*FieldSlowFn)(void *ctx, void *sf, QjsJitVal *sp, QjsJitIc *ic);
typedef int (*CallHelperFn)(void *ctx, void *sf, QjsJitVal *sp, uint32_t argc, uint32_t pc_off);
typedef int (*GetVarFn)(void *ctx, void *sf, QjsJitVal *sp, uint32_t atom, uint32_t pc_off);
typedef int (*NewObjFn)(void *ctx, QjsJitVal *sp);
typedef int (*PollIntFn)(void *ctx);
typedef int (*LocSlowFn)(void *ctx, void *sf, QjsJitVal *vars, uint32_t idx, uint32_t pc_off);
typedef int (*AddLocSlowFn)(void *ctx, void *sf, QjsJitVal *sp, uint32_t idx, uint32_t pc_off);
typedef int (*AtomOpFn)(void *ctx, void *sf, QjsJitVal *sp, uint32_t imm);
typedef int (*ZeroArgOpFn)(void *ctx, QjsJitVal *sp);
typedef int (*RefErrFn)(void *ctx, void *sf, uint32_t pc_off);

ALWAYS_INLINE void dup_val_inline(QjsJitVal v) {
    if (qjs_val_has_rc(v)) {
        (*(int32_t *)((uint8_t *)qjs_val_ptr(v) + QJS_OFF_REF_COUNT))++;
    }
}

ALWAYS_INLINE void free_val_inline(void *ctx, QjsJitVal v, FreeValFn slow_free) {
    if (qjs_val_has_rc(v)) {
        int32_t *rc = (int32_t *)((uint8_t *)qjs_val_ptr(v) + QJS_OFF_REF_COUNT);
        if (UNLIKELY(--(*rc) <= 0)) {
            slow_free(ctx, v);
        }
    }
}

/* ==================== Trampoline (SysV -> preserve_none) ==================== */

int64_t qjs_jit_trampoline(void *entry, void *ctx, void *sf,
                           QjsJitVal *sp, QjsJitVal *vars,
                           QjsJitVal *args, QjsJitVal *cpool,
                           QjsJitVal rloc0, QjsJitVal rloc1) {
    typedef int64_t (STENCIL_CC *EntryFn)(STENCIL_ARGS);
    return ((EntryFn)entry)(ctx, sf, sp, vars, args, cpool, 0, rloc0, rloc1);
}

/* ==================== Bailout & Return ==================== */

int64_t STENCIL_CC stencil_bailout(STENCIL_ARGS) {
    SF_CUR_SP(sf) = sp;
    return (int64_t)uimm16_0() + 1;
}

int64_t STENCIL_CC stencil_return(STENCIL_ARGS) {
    SF_JIT_RET(sf) = sp[-1];
    SF_CUR_SP(sf) = sp - 1;
    return 0;
}

int64_t STENCIL_CC stencil_return_undef(STENCIL_ARGS) {
    QjsJitVal v;
    v = qjs_mk_val((int)(QJS_TAG_UNDEFINED), (uint32_t)(0));
    SF_JIT_RET(sf) = v;
    SF_CUR_SP(sf) = sp;
    return 0;
}

/* ==================== Locals / Args / Constants / Stack ==================== */

int64_t STENCIL_CC stencil_push_i32(STENCIL_ARGS) {
    sp[0] = qjs_mk_i32(imm32_0());
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_push_special(STENCIL_ARGS) {
    sp[0] = qjs_mk_val((int)((int64_t)imm32_1()), (uint32_t)(imm32_0()));
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_push_const(STENCIL_ARGS) {
    QjsJitVal v = cpool[(uint32_t)imm32_0()];
    dup_val_inline(v);
    sp[0] = v;
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_get_loc0_loc1(STENCIL_ARGS) {
    QjsJitVal v0 = vars[0];
    QjsJitVal v1 = vars[1];
    dup_val_inline(v0);
    dup_val_inline(v1);
    sp[0] = v0;
    sp[1] = v1;
    sp += 2;
    NEXT();
}

int64_t STENCIL_CC stencil_set_loc_uninit(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    QjsJitVal old = vars[idx];
    vars[idx] = qjs_mk_val((int)(4), (uint32_t)(0)); /* JS_TAG_UNINITIALIZED */
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_get_loc_check(STENCIL_ARGS) {
    QjsJitVal v = vars[uimm16_0()];
    if (UNLIKELY(qjs_val_tag(v) == 4)) {
        HELPER_0(RefErrFn)(ctx, sf, uimm16_1());
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    dup_val_inline(v);
    sp[0] = v;
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_put_loc_check(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    QjsJitVal old = vars[idx];
    if (UNLIKELY(qjs_val_tag(old) == 4)) {
        HELPER_1(RefErrFn)(ctx, sf, uimm16_1());
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    vars[idx] = sp[-1];
    sp--;
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_get_loc(STENCIL_ARGS) {
    QjsJitVal v = vars[uimm16_0()];
    dup_val_inline(v);
    sp[0] = v;
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_put_loc(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    QjsJitVal old = vars[idx];
    vars[idx] = sp[-1];
    sp--;
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_set_loc(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    QjsJitVal v = sp[-1];
    QjsJitVal old = vars[idx];
    dup_val_inline(v);
    vars[idx] = v;
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_get_arg(STENCIL_ARGS) {
    QjsJitVal v = args[uimm16_0()];
    dup_val_inline(v);
    sp[0] = v;
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_put_arg(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    QjsJitVal old = args[idx];
    args[idx] = sp[-1];
    sp--;
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_set_arg(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    QjsJitVal v = sp[-1];
    QjsJitVal old = args[idx];
    dup_val_inline(v);
    args[idx] = v;
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_dup(STENCIL_ARGS) {
    QjsJitVal v = sp[-1];
    dup_val_inline(v);
    sp[0] = v;
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_drop(STENCIL_ARGS) {
    QjsJitVal v = sp[-1];
    sp--;
    free_val_inline(ctx, v, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_swap(STENCIL_ARGS) {
    QjsJitVal t = sp[-1];
    sp[-1] = sp[-2];
    sp[-2] = t;
    NEXT();
}

int64_t STENCIL_CC stencil_nip(STENCIL_ARGS) {
    QjsJitVal old = sp[-2];
    sp[-2] = sp[-1];
    sp--;
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_insert2(STENCIL_ARGS) {
    QjsJitVal top = sp[-1];
    sp[0] = top;
    sp[-1] = sp[-2];
    dup_val_inline(top);
    sp[-2] = top;
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_insert3(STENCIL_ARGS) {
    QjsJitVal top = sp[-1];
    sp[0] = top;
    sp[-1] = sp[-2];
    sp[-2] = sp[-3];
    dup_val_inline(top);
    sp[-3] = top;
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_perm3(STENCIL_ARGS) {
    QjsJitVal tmp = sp[-2];
    sp[-2] = sp[-3];
    sp[-3] = tmp;
    NEXT();
}

int64_t STENCIL_CC stencil_rot3l(STENCIL_ARGS) {
    QjsJitVal tmp = sp[-3];
    sp[-3] = sp[-2];
    sp[-2] = sp[-1];
    sp[-1] = tmp;
    NEXT();
}

int64_t STENCIL_CC stencil_dup1(STENCIL_ARGS) {
    QjsJitVal v = sp[-2];
    sp[0] = sp[-1];
    dup_val_inline(v);
    sp[-1] = v;
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_dup2(STENCIL_ARGS) {
    QjsJitVal v0 = sp[-2];
    QjsJitVal v1 = sp[-1];
    dup_val_inline(v0);
    dup_val_inline(v1);
    sp[0] = v0;
    sp[1] = v1;
    sp += 2;
    NEXT();
}

int64_t STENCIL_CC stencil_set_var_ref(STENCIL_ARGS) {
    void *vr = SF_JIT_VREFS(sf)[uimm16_0()];
    QjsJitVal *slot = VR_PVALUE(vr);
    QjsJitVal v = sp[-1];
    QjsJitVal old = *slot;
    dup_val_inline(v);
    *slot = v;
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_put_var(STENCIL_ARGS) {
    if (UNLIKELY(HELPER_0(GetVarFn)(ctx, sf, sp, (uint32_t)imm32_0(), (uint32_t)imm32_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_object(STENCIL_ARGS) {
    if (UNLIKELY(HELPER_0(NewObjFn)(ctx, sp) < 0)) {
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_to_propkey(STENCIL_ARGS) {
    int64_t t = qjs_val_tag(sp[-1]);
    if (LIKELY(t == QJS_TAG_INT || t == QJS_TAG_STRING || t == QJS_TAG_SYMBOL)) {
        NEXT();
    }
    if (UNLIKELY(HELPER_0(UnarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    NEXT();
}

int64_t STENCIL_CC stencil_to_propkey2(STENCIL_ARGS) {
    int64_t t_obj = qjs_val_tag(sp[-2]);
    int64_t t_key = qjs_val_tag(sp[-1]);
    if (LIKELY(t_obj != QJS_TAG_UNDEFINED && t_obj != QJS_TAG_NULL &&
               (t_key == QJS_TAG_INT || t_key == QJS_TAG_STRING || t_key == QJS_TAG_SYMBOL))) {
        NEXT();
    }
    if (UNLIKELY(HELPER_0(UnarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    NEXT();
}

int64_t STENCIL_CC stencil_instanceof(STENCIL_ARGS) {
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_typeof(STENCIL_ARGS) {
    HELPER_0(UnarySlowFn)(ctx, sf, sp, uimm16_0());
    NEXT();
}

/* ==================== Arithmetic & Bitwise ==================== */

int64_t STENCIL_CC stencil_add(STENCIL_ARGS) {
    int64_t t1 = qjs_val_tag(sp[-2]), t2 = qjs_val_tag(sp[-1]);
    if (LIKELY((t1 | t2) == 0)) {
        int32_t res;
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(sp[-2]), qjs_val_i32(sp[-1]), &res))) {
            sp[-2] = qjs_mk_i32(res);
            sp--;
            NEXT();
        }
        sp[-2] = qjs_mk_f64((double)qjs_val_i32(sp[-2]) + (double)qjs_val_i32(sp[-1]));
        sp--;
        NEXT();
    }
    if (LIKELY((qjs_tag_is_f64(t1) || t1 == QJS_TAG_INT) &&
               (qjs_tag_is_f64(t2) || t2 == QJS_TAG_INT))) {
        double a = (t1 == QJS_TAG_INT) ? (double)qjs_val_i32(sp[-2]) : qjs_val_f64(sp[-2]);
        double b = (t2 == QJS_TAG_INT) ? (double)qjs_val_i32(sp[-1]) : qjs_val_f64(sp[-1]);
        sp[-2] = qjs_mk_f64(a + b);
        sp--;
        NEXT();
    }
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_sub(STENCIL_ARGS) {
    int64_t t1 = qjs_val_tag(sp[-2]), t2 = qjs_val_tag(sp[-1]);
    if (LIKELY((t1 | t2) == 0)) {
        int32_t res;
        if (LIKELY(!__builtin_sub_overflow(qjs_val_i32(sp[-2]), qjs_val_i32(sp[-1]), &res))) {
            sp[-2] = qjs_mk_i32(res);
            sp--;
            NEXT();
        }
        sp[-2] = qjs_mk_f64((double)qjs_val_i32(sp[-2]) - (double)qjs_val_i32(sp[-1]));
        sp--;
        NEXT();
    }
    if (LIKELY((qjs_tag_is_f64(t1) || t1 == QJS_TAG_INT) &&
               (qjs_tag_is_f64(t2) || t2 == QJS_TAG_INT))) {
        double a = (t1 == QJS_TAG_INT) ? (double)qjs_val_i32(sp[-2]) : qjs_val_f64(sp[-2]);
        double b = (t2 == QJS_TAG_INT) ? (double)qjs_val_i32(sp[-1]) : qjs_val_f64(sp[-1]);
        sp[-2] = qjs_mk_f64(a - b);
        sp--;
        NEXT();
    }
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_mul(STENCIL_ARGS) {
    int64_t t1 = qjs_val_tag(sp[-2]), t2 = qjs_val_tag(sp[-1]);
    if (LIKELY((t1 | t2) == 0)) {
        int32_t a = qjs_val_i32(sp[-2]), b = qjs_val_i32(sp[-1]), res;
        if (LIKELY(!__builtin_mul_overflow(a, b, &res) && (res != 0 || (a >= 0 && b >= 0)))) {
            sp[-2] = qjs_mk_i32(res);
            sp--;
            NEXT();
        }
        sp[-2] = qjs_mk_f64((double)a * (double)b);
        sp--;
        NEXT();
    }
    if (LIKELY((qjs_tag_is_f64(t1) || t1 == QJS_TAG_INT) &&
               (qjs_tag_is_f64(t2) || t2 == QJS_TAG_INT))) {
        double a = (t1 == QJS_TAG_INT) ? (double)qjs_val_i32(sp[-2]) : qjs_val_f64(sp[-2]);
        double b = (t2 == QJS_TAG_INT) ? (double)qjs_val_i32(sp[-1]) : qjs_val_f64(sp[-1]);
        sp[-2] = qjs_mk_f64(a * b);
        sp--;
        NEXT();
    }
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_div(STENCIL_ARGS) {
    int64_t t1 = qjs_val_tag(sp[-2]), t2 = qjs_val_tag(sp[-1]);
    if (LIKELY((qjs_tag_is_f64(t1) || t1 == QJS_TAG_INT) &&
               (qjs_tag_is_f64(t2) || t2 == QJS_TAG_INT))) {
        double a = (t1 == QJS_TAG_INT) ? (double)qjs_val_i32(sp[-2]) : qjs_val_f64(sp[-2]);
        double b = (t2 == QJS_TAG_INT) ? (double)qjs_val_i32(sp[-1]) : qjs_val_f64(sp[-1]);
        sp[-2] = qjs_mk_f64(a / b);
        sp--;
        NEXT();
    }
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_mod(STENCIL_ARGS) {
    if (LIKELY((qjs_val_tag(sp[-2]) | qjs_val_tag(sp[-1])) == 0)) {
        int32_t a = qjs_val_i32(sp[-2]), b = qjs_val_i32(sp[-1]);
        if (LIKELY(b > 0 && a >= 0)) {
            sp[-2] = qjs_mk_i32(a % b);
            sp--;
            NEXT();
        }
    }
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

#define DEF_BIT_BINOP(name, expr) \
int64_t STENCIL_CC stencil_##name(STENCIL_ARGS) { \
    if (LIKELY((qjs_val_tag(sp[-2]) | qjs_val_tag(sp[-1])) == 0)) { \
        int32_t a = qjs_val_i32(sp[-2]), b = qjs_val_i32(sp[-1]); \
        sp[-2] = qjs_mk_i32((int32_t)(expr)); \
        sp--; \
        NEXT(); \
    } \
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) { \
        SF_CUR_SP(sf) = sp - 2; \
        return -1; \
    } \
    sp--; \
    NEXT(); \
}

DEF_BIT_BINOP(shl, (uint32_t)a << (b & 31))
DEF_BIT_BINOP(sar, a >> (b & 31))
DEF_BIT_BINOP(and, a & b)
DEF_BIT_BINOP(or,  a | b)
DEF_BIT_BINOP(xor, a ^ b)

int64_t STENCIL_CC stencil_shr(STENCIL_ARGS) {
    if (LIKELY((qjs_val_tag(sp[-2]) | qjs_val_tag(sp[-1])) == 0)) {
        uint32_t r = (uint32_t)qjs_val_i32(sp[-2]) >> (qjs_val_i32(sp[-1]) & 31);
        if (LIKELY(r <= 0x7fffffffu)) {
            sp[-2] = qjs_mk_i32((int32_t)r);
        } else {
            sp[-2] = qjs_mk_f64((double)r);
        }
        sp--;
        NEXT();
    }
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_inc_loc(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    if (LIKELY(qjs_val_tag(vars[idx]) == QJS_TAG_INT)) {
        int32_t res;
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(vars[idx]), 1, &res))) {
            vars[idx] = qjs_mk_i32(res);
            NEXT();
        }
        /* INT32_MAX + 1 = 2147483648.0 = 0x41e0000000000000ULL */
        uint64_t ov = 0x41e0000000000000ULL;
        __asm__("" : "+r"(ov));
        vars[idx] = ov + QJS_FLOAT64_ADDEND_64;
        NEXT();
    }
    if (LIKELY(qjs_val_is_f64(vars[idx]))) {
        uint64_t one_bits = 0x3ff0000000000000ULL;
        __asm__("" : "+r"(one_bits));
        double one;
        __builtin_memcpy(&one, &one_bits, 8);
        vars[idx] = qjs_mk_f64(qjs_val_f64(vars[idx]) + one);
        NEXT();
    }
    if (UNLIKELY(HELPER_0(LocSlowFn)(ctx, sf, vars, idx, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    NEXT();
}

int64_t STENCIL_CC stencil_dec_loc(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    if (LIKELY(qjs_val_tag(vars[idx]) == QJS_TAG_INT)) {
        int32_t res;
        if (LIKELY(!__builtin_sub_overflow(qjs_val_i32(vars[idx]), 1, &res))) {
            vars[idx] = qjs_mk_i32(res);
            NEXT();
        }
        /* INT32_MIN - 1 = -2147483649.0 = 0xc1e0000000200000ULL */
        uint64_t ov = 0xc1e0000000200000ULL;
        __asm__("" : "+r"(ov));
        vars[idx] = ov + QJS_FLOAT64_ADDEND_64;
        NEXT();
    }
    if (LIKELY(qjs_val_is_f64(vars[idx]))) {
        uint64_t one_bits = 0x3ff0000000000000ULL;
        __asm__("" : "+r"(one_bits));
        double one;
        __builtin_memcpy(&one, &one_bits, 8);
        vars[idx] = qjs_mk_f64(qjs_val_f64(vars[idx]) - one);
        NEXT();
    }
    if (UNLIKELY(HELPER_0(LocSlowFn)(ctx, sf, vars, idx, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    NEXT();
}

int64_t STENCIL_CC stencil_add_loc(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    int64_t t1 = qjs_val_tag(vars[idx]), t2 = qjs_val_tag(sp[-1]);
    if (LIKELY((t1 | t2) == 0)) {
        int32_t res;
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(vars[idx]), qjs_val_i32(sp[-1]), &res))) {
            vars[idx] = qjs_mk_i32(res);
            sp--;
            NEXT();
        }
        vars[idx] = qjs_mk_f64((double)qjs_val_i32(vars[idx]) + (double)qjs_val_i32(sp[-1]));
        sp--;
        NEXT();
    }
    if (LIKELY((qjs_tag_is_f64(t1) || t1 == QJS_TAG_INT) &&
               (qjs_tag_is_f64(t2) || t2 == QJS_TAG_INT))) {
        double a = (t1 == QJS_TAG_INT) ? (double)qjs_val_i32(vars[idx]) : qjs_val_f64(vars[idx]);
        double b = (t2 == QJS_TAG_INT) ? (double)qjs_val_i32(sp[-1]) : qjs_val_f64(sp[-1]);
        vars[idx] = qjs_mk_f64(a + b);
        sp--;
        NEXT();
    }
    if (UNLIKELY(HELPER_0(AddLocSlowFn)(ctx, sf, sp, idx, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT();
}

/* ==================== Comparisons & Branches ==================== */

#define DEF_CMP_OP(name, op) \
int64_t STENCIL_CC stencil_##name(STENCIL_ARGS) { \
    int64_t t1 = qjs_val_tag(sp[-2]), t2 = qjs_val_tag(sp[-1]); \
    if (LIKELY((t1 | t2) == 0)) { \
        sp[-2] = qjs_mk_bool((qjs_val_i32(sp[-2]) op qjs_val_i32(sp[-1]))); \
        sp--; \
        NEXT(); \
    } \
    if (LIKELY((qjs_tag_is_f64(t1) || t1 == QJS_TAG_INT) && \
               (qjs_tag_is_f64(t2) || t2 == QJS_TAG_INT))) { \
        double a = (t1 == QJS_TAG_INT) ? (double)qjs_val_i32(sp[-2]) : qjs_val_f64(sp[-2]); \
        double b = (t2 == QJS_TAG_INT) ? (double)qjs_val_i32(sp[-1]) : qjs_val_f64(sp[-1]); \
        sp[-2] = qjs_mk_bool((a op b)); \
        sp--; \
        NEXT(); \
    } \
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) { \
        SF_CUR_SP(sf) = sp - 2; \
        return -1; \
    } \
    sp--; \
    NEXT(); \
}

DEF_CMP_OP(lt,  <)
DEF_CMP_OP(lte, <=)
DEF_CMP_OP(gt,  >)
DEF_CMP_OP(gte, >=)

int64_t STENCIL_CC stencil_push_this(STENCIL_ARGS) {
    QjsJitVal v = SF_JIT_THIS(sf);
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_OBJECT)) {
        dup_val_inline(v);
        sp[0] = v;
        sp++;
        NEXT();
    }
    SF_CUR_SP(sf) = sp;
    return (int64_t)uimm16_0() + 1;
}

int64_t STENCIL_CC stencil_get_var_ref(STENCIL_ARGS) {
    void *vr = SF_JIT_VREFS(sf)[uimm16_0()];
    QjsJitVal v = *VR_PVALUE(vr);
    dup_val_inline(v);
    sp[0] = v;
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_put_var_ref(STENCIL_ARGS) {
    void *vr = SF_JIT_VREFS(sf)[uimm16_0()];
    QjsJitVal *slot = VR_PVALUE(vr);
    QjsJitVal old = *slot;
    *slot = sp[-1];
    sp--;
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_get_var(STENCIL_ARGS) {
    if (UNLIKELY(HELPER_0(GetVarFn)(ctx, sf, sp, (uint32_t)imm32_0(), (uint32_t)imm32_1()) < 0)) {
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_is_undefined_or_null(STENCIL_ARGS) {
    QjsJitVal v = sp[-1];
    int r = (qjs_val_tag(v) == QJS_TAG_UNDEFINED || qjs_val_tag(v) == QJS_TAG_NULL);
    free_val_inline(ctx, v, HELPER_0(FreeValFn));
    sp[-1] = qjs_mk_bool(r);
    NEXT();
}

int64_t STENCIL_CC stencil_is_null(STENCIL_ARGS) {
    QjsJitVal v = sp[-1];
    int r = (qjs_val_tag(v) == QJS_TAG_NULL);
    free_val_inline(ctx, v, HELPER_0(FreeValFn));
    sp[-1] = qjs_mk_bool(r);
    NEXT();
}

int64_t STENCIL_CC stencil_is_undefined(STENCIL_ARGS) {
    QjsJitVal v = sp[-1];
    int r = (qjs_val_tag(v) == QJS_TAG_UNDEFINED);
    free_val_inline(ctx, v, HELPER_0(FreeValFn));
    sp[-1] = qjs_mk_bool(r);
    NEXT();
}

int64_t STENCIL_CC stencil_eq(STENCIL_ARGS) {
    int64_t t1 = qjs_val_tag(sp[-2]), t2 = qjs_val_tag(sp[-1]);
    if (LIKELY((t1 | t2) == 0)) {
        sp[-2] = qjs_mk_bool(qjs_val_i32(sp[-2]) == qjs_val_i32(sp[-1]));
        sp--;
        NEXT();
    }
    if (LIKELY(t1 == QJS_TAG_OBJECT && t2 == QJS_TAG_OBJECT)) {
        int eq = (qjs_val_ptr(sp[-2]) == qjs_val_ptr(sp[-1]));
        FreeValFn f = HELPER_1(FreeValFn);
        free_val_inline(ctx, sp[-2], f);
        free_val_inline(ctx, sp[-1], f);
        sp[-2] = qjs_mk_bool(eq);
        sp--;
        NEXT();
    }
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_neq(STENCIL_ARGS) {
    int64_t t1 = qjs_val_tag(sp[-2]), t2 = qjs_val_tag(sp[-1]);
    if (LIKELY((t1 | t2) == 0)) {
        sp[-2] = qjs_mk_bool((qjs_val_i32(sp[-2]) != qjs_val_i32(sp[-1])));
        sp--;
        NEXT();
    }
    if (LIKELY(t1 == QJS_TAG_OBJECT && t2 == QJS_TAG_OBJECT)) {
        int neq = (qjs_val_ptr(sp[-2]) != qjs_val_ptr(sp[-1]));
        FreeValFn f = HELPER_1(FreeValFn);
        free_val_inline(ctx, sp[-2], f);
        free_val_inline(ctx, sp[-1], f);
        sp[-2] = qjs_mk_bool(neq);
        sp--;
        NEXT();
    }
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_strict_eq(STENCIL_ARGS) {
    int64_t t1 = qjs_val_tag(sp[-2]), t2 = qjs_val_tag(sp[-1]);
    if (LIKELY((t1 | t2) == 0)) {
        sp[-2] = qjs_mk_bool(qjs_val_i32(sp[-2]) == qjs_val_i32(sp[-1]));
        sp--;
        NEXT();
    }
    if (LIKELY(t1 == QJS_TAG_OBJECT && t2 == QJS_TAG_OBJECT)) {
        int eq = (qjs_val_ptr(sp[-2]) == qjs_val_ptr(sp[-1]));
        FreeValFn f = HELPER_1(FreeValFn);
        free_val_inline(ctx, sp[-2], f);
        free_val_inline(ctx, sp[-1], f);
        sp[-2] = qjs_mk_bool(eq);
        sp--;
        NEXT();
    }
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_if_false(STENCIL_ARGS) {
    QjsJitVal v = sp[-1];
    sp--;
    int b;
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_BOOL || qjs_val_tag(v) == QJS_TAG_INT)) {
        b = (qjs_val_i32(v) != 0);
    } else if (qjs_val_tag(v) == QJS_TAG_UNDEFINED || qjs_val_tag(v) == QJS_TAG_NULL) {
        b = 0;
    } else {
        b = HELPER_0(ToBoolSlowFn)(ctx, v);
    }
    if (!b) {
        TARGET();
    }
    NEXT();
}

int64_t STENCIL_CC stencil_if_true(STENCIL_ARGS) {
    QjsJitVal v = sp[-1];
    sp--;
    int b;
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_BOOL || qjs_val_tag(v) == QJS_TAG_INT)) {
        b = (qjs_val_i32(v) != 0);
    } else if (qjs_val_tag(v) == QJS_TAG_UNDEFINED || qjs_val_tag(v) == QJS_TAG_NULL) {
        b = 0;
    } else {
        b = HELPER_0(ToBoolSlowFn)(ctx, v);
    }
    if (b) {
        TARGET();
    }
    NEXT();
}

int64_t STENCIL_CC stencil_goto(STENCIL_ARGS) {
    TARGET();
}

int64_t STENCIL_CC stencil_strict_neq(STENCIL_ARGS) {
    int64_t t1 = qjs_val_tag(sp[-2]), t2 = qjs_val_tag(sp[-1]);
    if (LIKELY((t1 | t2) == 0)) {
        sp[-2] = qjs_mk_bool((qjs_val_i32(sp[-2]) != qjs_val_i32(sp[-1])));
        sp--;
        NEXT();
    }
    if (LIKELY(t1 == QJS_TAG_OBJECT && t2 == QJS_TAG_OBJECT)) {
        int neq = (qjs_val_ptr(sp[-2]) != qjs_val_ptr(sp[-1]));
        FreeValFn f = HELPER_1(FreeValFn);
        free_val_inline(ctx, sp[-2], f);
        free_val_inline(ctx, sp[-1], f);
        sp[-2] = qjs_mk_bool(neq);
        sp--;
        NEXT();
    }
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_lnot(STENCIL_ARGS) {
    QjsJitVal v = sp[-1];
    int b;
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_BOOL || qjs_val_tag(v) == QJS_TAG_INT)) {
        b = (qjs_val_i32(v) != 0);
    } else if (qjs_val_tag(v) == QJS_TAG_UNDEFINED || qjs_val_tag(v) == QJS_TAG_NULL) {
        b = 0;
    } else {
        b = HELPER_0(ToBoolSlowFn)(ctx, v);
    }
    sp[-1] = qjs_mk_bool(!b);
    NEXT();
}

int64_t STENCIL_CC stencil_neg(STENCIL_ARGS) {
    int64_t t = qjs_val_tag(sp[-1]);
    if (LIKELY(t == QJS_TAG_INT)) {
        int32_t v = qjs_val_i32(sp[-1]);
        if (LIKELY(v != 0 && v != (-2147483647 - 1))) {
            sp[-1] = qjs_mk_i32(-v);
            NEXT();
        }
    } else if (qjs_tag_is_f64(t)) {
        sp[-1] = qjs_mk_f64(-qjs_val_f64(sp[-1]));
        NEXT();
    }
    SF_CUR_SP(sf) = sp;
    return (int64_t)uimm16_0() + 1;
}

int64_t STENCIL_CC stencil_not(STENCIL_ARGS) {
    if (LIKELY(qjs_val_tag(sp[-1]) == QJS_TAG_INT)) {
        sp[-1] = qjs_mk_i32(~qjs_val_i32(sp[-1]));
        NEXT();
    }
    SF_CUR_SP(sf) = sp;
    return (int64_t)uimm16_0() + 1;
}

int64_t STENCIL_CC stencil_inc(STENCIL_ARGS) {
    if (LIKELY(qjs_val_tag(sp[-1]) == QJS_TAG_INT)) {
        int32_t res;
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(sp[-1]), 1, &res))) {
            sp[-1] = qjs_mk_i32(res);
            NEXT();
        }
        uint64_t ov = 0x41e0000000000000ULL;
        __asm__("" : "+r"(ov));
        sp[-1] = ov + QJS_FLOAT64_ADDEND_64;
        NEXT();
    }
    SF_CUR_SP(sf) = sp;
    return (int64_t)uimm16_0() + 1;
}

int64_t STENCIL_CC stencil_dec(STENCIL_ARGS) {
    if (LIKELY(qjs_val_tag(sp[-1]) == QJS_TAG_INT)) {
        int32_t res;
        if (LIKELY(!__builtin_sub_overflow(qjs_val_i32(sp[-1]), 1, &res))) {
            sp[-1] = qjs_mk_i32(res);
            NEXT();
        }
        uint64_t ov = 0xc1e0000000200000ULL;
        __asm__("" : "+r"(ov));
        sp[-1] = ov + QJS_FLOAT64_ADDEND_64;
        NEXT();
    }
    SF_CUR_SP(sf) = sp;
    return (int64_t)uimm16_0() + 1;
}

int64_t STENCIL_CC stencil_post_inc(STENCIL_ARGS) {
    if (LIKELY(qjs_val_tag(sp[-1]) == QJS_TAG_INT)) {
        int32_t v = qjs_val_i32(sp[-1]), res;
        if (LIKELY(!__builtin_add_overflow(v, 1, &res))) {
            sp[0] = qjs_mk_i32(res);
            sp++;
            NEXT();
        }
    }
    SF_CUR_SP(sf) = sp;
    return (int64_t)uimm16_0() + 1;
}

int64_t STENCIL_CC stencil_post_dec(STENCIL_ARGS) {
    if (LIKELY(qjs_val_tag(sp[-1]) == QJS_TAG_INT)) {
        int32_t v = qjs_val_i32(sp[-1]), res;
        if (LIKELY(!__builtin_sub_overflow(v, 1, &res))) {
            sp[0] = qjs_mk_i32(res);
            sp++;
            NEXT();
        }
    }
    SF_CUR_SP(sf) = sp;
    return (int64_t)uimm16_0() + 1;
}

int64_t STENCIL_CC stencil_goto_back(STENCIL_ARGS) {
    void **int_handler_ptr = (void **)IMM64_0();
    if (UNLIKELY(*int_handler_ptr != NULL)) {
        if (UNLIKELY(HELPER_0(PollIntFn)(ctx) != 0)) {
            SF_CUR_SP(sf) = sp;
            return -1;
        }
    }
    TARGET();
}

/* ==================== JSShape IC Property Access ==================== */

int64_t STENCIL_CC stencil_get_field(STENCIL_ARGS) {
    QjsJitVal obj = sp[-1];
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    uint64_t *proto_epoch_ptr = (uint64_t *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
        QjsJitIcEntry *e = &ic->entries[0];
        if (LIKELY(e->shape_id == sid)) {
            QjsJitVal val;
            if (LIKELY(e->proto_epoch == 0)) {
                val = OBJ_PROP(p)[e->prop_idx].value;
                dup_val_inline(val);
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp[-1] = val;
                NEXT();
            } else if (LIKELY(e->proto_epoch == *proto_epoch_ptr)) {
                val = OBJ_PROP(e->holder)[e->prop_idx].value;
                dup_val_inline(val);
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp[-1] = val;
                NEXT();
            }
        }
        for (int k = 1; k < QJS_IC_SLOTS_JIT; k++) {
            e = &ic->entries[k];
            if (e->shape_id == sid) {
                QjsJitVal val;
                if (LIKELY(e->proto_epoch == 0)) {
                    val = OBJ_PROP(p)[e->prop_idx].value;
                    dup_val_inline(val);
                    free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                    sp[-1] = val;
                    NEXT();
                } else if (LIKELY(e->proto_epoch == *proto_epoch_ptr)) {
                    val = OBJ_PROP(e->holder)[e->prop_idx].value;
                    dup_val_inline(val);
                    free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                    sp[-1] = val;
                    NEXT();
                }
            }
        }
    }
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    NEXT();
}

int64_t STENCIL_CC stencil_get_field_mono(STENCIL_ARGS) {
    QjsJitVal obj = sp[-1];
    QjsJitIc *ic = (QjsJitIc *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
        if (LIKELY(sid == IMM64_0())) {
            QjsJitVal val = OBJ_PROP(p)[uimm16_0()].value;
            dup_val_inline(val);
            free_val_inline(ctx, obj, HELPER_1(FreeValFn));
            sp[-1] = val;
            NEXT();
        }
        for (int k = 0; k < QJS_IC_SLOTS_JIT; k++) {
            QjsJitIcEntry *e = &ic->entries[k];
            if (e->shape_id == sid && LIKELY(e->proto_epoch == 0)) {
                QjsJitVal val = OBJ_PROP(p)[e->prop_idx].value;
                dup_val_inline(val);
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp[-1] = val;
                NEXT();
            }
        }
    }
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    NEXT();
}

int64_t STENCIL_CC stencil_get_field2(STENCIL_ARGS) {
    QjsJitVal obj = sp[-1];
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    uint64_t *proto_epoch_ptr = (uint64_t *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
        QjsJitIcEntry *e = &ic->entries[0];
        if (LIKELY(e->shape_id == sid)) {
            QjsJitVal val;
            if (LIKELY(e->proto_epoch == 0)) {
                val = OBJ_PROP(p)[e->prop_idx].value;
                dup_val_inline(val);
                sp[0] = val;
                sp++;
                NEXT();
            } else if (LIKELY(e->proto_epoch == *proto_epoch_ptr)) {
                val = OBJ_PROP(e->holder)[e->prop_idx].value;
                dup_val_inline(val);
                sp[0] = val;
                sp++;
                NEXT();
            }
        }
        for (int k = 1; k < QJS_IC_SLOTS_JIT; k++) {
            e = &ic->entries[k];
            if (e->shape_id == sid) {
                QjsJitVal val;
                if (LIKELY(e->proto_epoch == 0)) {
                    val = OBJ_PROP(p)[e->prop_idx].value;
                    dup_val_inline(val);
                    sp[0] = val;
                    sp++;
                    NEXT();
                } else if (LIKELY(e->proto_epoch == *proto_epoch_ptr)) {
                    val = OBJ_PROP(e->holder)[e->prop_idx].value;
                    dup_val_inline(val);
                    sp[0] = val;
                    sp++;
                    NEXT();
                }
            }
        }
    }
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_put_field(STENCIL_ARGS) {
    QjsJitVal obj = sp[-2];
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
        QjsJitIcEntry *e = &ic->entries[0];
        if (LIKELY(e->shape_id == sid)) {
            QjsJitVal *slot = &OBJ_PROP(p)[e->prop_idx].value;
            QjsJitVal old = *slot;
            *slot = sp[-1];
            FreeValFn f = HELPER_1(FreeValFn);
            free_val_inline(ctx, old, f);
            free_val_inline(ctx, obj, f);
            sp -= 2;
            NEXT();
        }
        for (int k = 1; k < QJS_IC_SLOTS_JIT; k++) {
            e = &ic->entries[k];
            if (e->shape_id == sid) {
                QjsJitVal *slot = &OBJ_PROP(p)[e->prop_idx].value;
                QjsJitVal old = *slot;
                *slot = sp[-1];
                FreeValFn f = HELPER_1(FreeValFn);
                free_val_inline(ctx, old, f);
                free_val_inline(ctx, obj, f);
                sp -= 2;
                NEXT();
            }
        }
    }
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT();
}

int64_t STENCIL_CC stencil_put_field_mono(STENCIL_ARGS) {
    QjsJitVal obj = sp[-2];
    QjsJitIc *ic = (QjsJitIc *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
        if (LIKELY(sid == IMM64_0())) {
            QjsJitVal *slot = &OBJ_PROP(p)[uimm16_0()].value;
            QjsJitVal old = *slot;
            *slot = sp[-1];
            FreeValFn f = HELPER_1(FreeValFn);
            free_val_inline(ctx, old, f);
            free_val_inline(ctx, obj, f);
            sp -= 2;
            NEXT();
        }
        for (int k = 0; k < QJS_IC_SLOTS_JIT; k++) {
            QjsJitIcEntry *e = &ic->entries[k];
            if (e->shape_id == sid) {
                QjsJitVal *slot = &OBJ_PROP(p)[e->prop_idx].value;
                QjsJitVal old = *slot;
                *slot = sp[-1];
                FreeValFn f = HELPER_1(FreeValFn);
                free_val_inline(ctx, old, f);
                free_val_inline(ctx, obj, f);
                sp -= 2;
                NEXT();
            }
        }
    }
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT();
}

/* ==================== Array / TypedArray Fast Paths ==================== */

int64_t STENCIL_CC stencil_get_array_el(STENCIL_ARGS) {
    QjsJitVal obj = sp[-2];
    QjsJitVal idx = sp[-1];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT && qjs_val_tag(idx) == QJS_TAG_INT)) {
        void *p = qjs_val_ptr(obj);
        uint32_t i = (uint32_t)qjs_val_i32(idx);
        if (LIKELY((OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK) && i < OBJ_ARRAY_COUNT(p))) {
            uint16_t cid = OBJ_CLASS_ID(p);
            if (cid == QJS_CLASS_ARRAY) {
                QjsJitVal v = ((QjsJitVal *)OBJ_ARRAY_PTR(p))[i];
                dup_val_inline(v);
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp[-2] = v;
                sp--;
                NEXT();
            } else if (cid == QJS_CLASS_INT32_ARRAY) {
                int32_t iv = ((int32_t *)OBJ_ARRAY_PTR(p))[i];
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp[-2] = qjs_mk_i32(iv);
                sp--;
                NEXT();
            } else if (cid == QJS_CLASS_FLOAT64_ARRAY) {
                double dv = ((double *)OBJ_ARRAY_PTR(p))[i];
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp[-2] = qjs_mk_f64(dv);
                sp--;
                NEXT();
            }
        }
    }
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_put_array_el(STENCIL_ARGS) {
    QjsJitVal obj = sp[-3];
    QjsJitVal idx = sp[-2];
    QjsJitVal val = sp[-1];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT && qjs_val_tag(idx) == QJS_TAG_INT)) {
        void *p = qjs_val_ptr(obj);
        uint32_t i = (uint32_t)qjs_val_i32(idx);
        if (LIKELY((OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK) && i < OBJ_ARRAY_COUNT(p))) {
            uint16_t cid = OBJ_CLASS_ID(p);
            if (cid == QJS_CLASS_ARRAY) {
                QjsJitVal *slot = &((QjsJitVal *)OBJ_ARRAY_PTR(p))[i];
                QjsJitVal old = *slot;
                *slot = val;
                FreeValFn f = HELPER_1(FreeValFn);
                free_val_inline(ctx, old, f);
                free_val_inline(ctx, obj, f);
                sp -= 3;
                NEXT();
            } else if (cid == QJS_CLASS_INT32_ARRAY && qjs_val_tag(val) == QJS_TAG_INT) {
                ((int32_t *)OBJ_ARRAY_PTR(p))[i] = qjs_val_i32(val);
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp -= 3;
                NEXT();
            } else if (cid == QJS_CLASS_FLOAT64_ARRAY && (qjs_val_is_f64(val) || qjs_val_tag(val) == QJS_TAG_INT)) {
                ((double *)OBJ_ARRAY_PTR(p))[i] = (qjs_val_tag(val) == QJS_TAG_INT) ? (double)qjs_val_i32(val) : qjs_val_f64(val);
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp -= 3;
                NEXT();
            }
        }
    }
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 3;
        return -1;
    }
    sp -= 3;
    NEXT();
}

int64_t STENCIL_CC stencil_get_length(STENCIL_ARGS) {
    QjsJitVal obj = sp[-1];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint16_t cid = OBJ_CLASS_ID(p);
        if (cid == QJS_CLASS_ARRAY) {
            /* JS_CLASS_ARRAY always stores its length property at prop[0] */
            QjsJitVal len_val = OBJ_PROP(p)[0].value;
            if (LIKELY(qjs_val_tag(len_val) == QJS_TAG_INT)) {
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp[-1] = len_val;
                NEXT();
            }
        } else if (cid >= 22 && cid <= 33 && (OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK)) {
            /* TypedArrays store element count directly in u.array.count */
            uint32_t cnt = OBJ_ARRAY_COUNT(p);
            free_val_inline(ctx, obj, HELPER_1(FreeValFn));
            sp[-1] = qjs_mk_i32((int32_t)cnt);
            NEXT();
        }
    }
    if (UNLIKELY(HELPER_0(UnarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    NEXT();
}

/* ==================== Calls ==================== */

int64_t STENCIL_CC stencil_call(STENCIL_ARGS) {
    uint32_t argc = uimm16_0();
    QjsJitVal *call_argv = sp - argc;
    QjsJitVal func_obj = call_argv[-1];
    if (LIKELY(qjs_val_tag(func_obj) == QJS_TAG_OBJECT)) {
        void *fp = qjs_val_ptr(func_obj);
        if (LIKELY(OBJ_CLASS_ID(fp) == QJS_CLASS_BYTECODE_FUNCTION)) {
            void *bc = OBJ_FUNC_BC(fp);
            uint8_t flags = BC_JIT_FLAGS(bc);
            if (LIKELY((flags & QJS_JIT_FLAG_LEAF_CALL) &&
                       !(flags & QJS_JIT_FLAG_NEEDS_OBJ_THIS) &&
                       argc >= (uint32_t)BC_ARG_COUNT(bc) &&
                       BC_REALM(bc) == ctx)) {
                uint8_t mini_sf[96];
                QjsJitVal mini_stack[8];
                uint32_t var_count = BC_VAR_COUNT(bc);
                SF_CUR_FUNC(mini_sf) = func_obj;
                SF_JIT_THIS(mini_sf) = QJS_VAL_UNDEFINED;
                if (var_count > 0) mini_stack[0] = QJS_VAL_UNDEFINED;
                if (var_count > 1) mini_stack[1] = QJS_VAL_UNDEFINED;
                int64_t res = ((LeafEntryFn)BC_JIT_ENTRY(bc))(
                    ctx, mini_sf, mini_stack + var_count, mini_stack, call_argv,
                    BC_CPOOL(bc), 0, QJS_VAL_UNDEFINED, QJS_VAL_UNDEFINED);
                FreeValFn f = HELPER_1(FreeValFn);
                if (var_count > 0) free_val_inline(ctx, mini_stack[0], f);
                if (var_count > 1) free_val_inline(ctx, mini_stack[1], f);
                free_val_inline(ctx, func_obj, f);
                for (uint32_t i = 0; i < argc; i++)
                    free_val_inline(ctx, call_argv[i], f);
                if (UNLIKELY(res < 0)) {
                    QjsJitVal *end_sp = SF_CUR_SP(mini_sf);
                    for (QjsJitVal *pv = mini_stack + var_count; pv < end_sp; pv++)
                        free_val_inline(ctx, *pv, f);
                    SF_CUR_SP(sf) = sp - argc - 1;
                    return -1;
                }
                call_argv[-1] = SF_JIT_RET(mini_sf);
                sp -= argc;
                NEXT();
            }
        }
    }
    if (UNLIKELY(HELPER_0(CallHelperFn)(ctx, sf, sp, argc, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - argc - 1;
        return -1;
    }
    sp -= argc;
    NEXT();
}

int64_t STENCIL_CC stencil_call_method(STENCIL_ARGS) {
    uint32_t argc = uimm16_0();
    QjsJitVal *call_argv = sp - argc;
    QjsJitVal func_obj = call_argv[-1];
    QjsJitVal this_obj = call_argv[-2];
    if (LIKELY(qjs_val_tag(func_obj) == QJS_TAG_OBJECT)) {
        void *fp = qjs_val_ptr(func_obj);
        if (LIKELY(OBJ_CLASS_ID(fp) == QJS_CLASS_BYTECODE_FUNCTION)) {
            void *bc = OBJ_FUNC_BC(fp);
            uint8_t flags = BC_JIT_FLAGS(bc);
            if (LIKELY((flags & QJS_JIT_FLAG_LEAF_CALL) &&
                       argc >= (uint32_t)BC_ARG_COUNT(bc) &&
                       BC_REALM(bc) == ctx &&
                       (!(flags & QJS_JIT_FLAG_NEEDS_OBJ_THIS) || qjs_val_tag(this_obj) == QJS_TAG_OBJECT))) {
                uint8_t mini_sf[96];
                QjsJitVal mini_stack[8];
                uint32_t var_count = BC_VAR_COUNT(bc);
                SF_CUR_FUNC(mini_sf) = func_obj;
                SF_JIT_THIS(mini_sf) = this_obj;
                if (var_count > 0) mini_stack[0] = QJS_VAL_UNDEFINED;
                if (var_count > 1) mini_stack[1] = QJS_VAL_UNDEFINED;
                int64_t res = ((LeafEntryFn)BC_JIT_ENTRY(bc))(
                    ctx, mini_sf, mini_stack + var_count, mini_stack, call_argv,
                    BC_CPOOL(bc), 0, QJS_VAL_UNDEFINED, QJS_VAL_UNDEFINED);
                FreeValFn f = HELPER_1(FreeValFn);
                if (var_count > 0) free_val_inline(ctx, mini_stack[0], f);
                if (var_count > 1) free_val_inline(ctx, mini_stack[1], f);
                free_val_inline(ctx, this_obj, f);
                free_val_inline(ctx, func_obj, f);
                for (uint32_t i = 0; i < argc; i++)
                    free_val_inline(ctx, call_argv[i], f);
                if (UNLIKELY(res < 0)) {
                    QjsJitVal *end_sp = SF_CUR_SP(mini_sf);
                    for (QjsJitVal *pv = mini_stack + var_count; pv < end_sp; pv++)
                        free_val_inline(ctx, *pv, f);
                    SF_CUR_SP(sf) = sp - argc - 2;
                    return -1;
                }
                call_argv[-2] = SF_JIT_RET(mini_sf);
                sp -= (argc + 1);
                NEXT();
            }
        }
    }
    if (UNLIKELY(HELPER_0(CallHelperFn)(ctx, sf, sp, argc, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - argc - 2;
        return -1;
    }
    sp -= (argc + 1);
    NEXT();
}

int64_t STENCIL_CC stencil_tail_call(STENCIL_ARGS) {
    uint32_t argc = uimm16_0();
    if (UNLIKELY(HELPER_0(CallHelperFn)(ctx, sf, sp, argc, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - argc - 1;
        return -1;
    }
    sp -= argc;
    SF_JIT_RET(sf) = sp[-1];
    SF_CUR_SP(sf) = sp - 1;
    return 0;
}

int64_t STENCIL_CC stencil_tail_call_method(STENCIL_ARGS) {
    uint32_t argc = uimm16_0();
    if (UNLIKELY(HELPER_0(CallHelperFn)(ctx, sf, sp, argc, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - argc - 2;
        return -1;
    }
    sp -= (argc + 1);
    SF_JIT_RET(sf) = sp[-1];
    SF_CUR_SP(sf) = sp - 1;
    return 0;
}

int64_t STENCIL_CC stencil_call_constructor(STENCIL_ARGS) {
    uint32_t argc = uimm16_0();
    if (UNLIKELY(HELPER_0(CallHelperFn)(ctx, sf, sp, argc, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - argc - 2;
        return -1;
    }
    sp -= (argc + 1);
    NEXT();
}

/* ==================== Top-Bailout Elimination Stencils ==================== */

int64_t STENCIL_CC stencil_array_from(STENCIL_ARGS) {
    uint32_t count = (uint32_t)imm32_0();
    if (UNLIKELY(HELPER_0(AtomOpFn)(ctx, sf, sp, count) < 0)) {
        SF_CUR_SP(sf) = sp - count;
        return -1;
    }
    sp = sp - count + 1;
    NEXT();
}

int64_t STENCIL_CC stencil_define_field(STENCIL_ARGS) {
    if (UNLIKELY(HELPER_0(AtomOpFn)(ctx, sf, sp, (uint32_t)imm32_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_push_atom_value(STENCIL_ARGS) {
    if (UNLIKELY(HELPER_0(AtomOpFn)(ctx, sf, sp, (uint32_t)imm32_0()) < 0)) {
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_push_empty_string(STENCIL_ARGS) {
    HELPER_0(ZeroArgOpFn)(ctx, sp);
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_fclosure(STENCIL_ARGS) {
    if (UNLIKELY(HELPER_0(AtomOpFn)(ctx, sf, sp, (uint32_t)imm32_0()) < 0)) {
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_regexp(STENCIL_ARGS) {
    if (UNLIKELY(HELPER_0(ZeroArgOpFn)(ctx, sp) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_special_object(STENCIL_ARGS) {
    if (UNLIKELY(HELPER_0(AtomOpFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_get_loc_check_tos(STENCIL_ARGS) {
    QjsJitVal v = vars[uimm16_0()];
    if (UNLIKELY(qjs_val_tag(v) == 4)) {
        HELPER_0(RefErrFn)(ctx, sf, uimm16_1());
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    dup_val_inline(v);
    NEXT_TOS(v);
}

int64_t STENCIL_CC stencil_get_loc_check_s1(STENCIL_ARGS) {
    FLUSH_TOS();
    QjsJitVal v = vars[uimm16_0()];
    if (UNLIKELY(qjs_val_tag(v) == 4)) {
        HELPER_0(RefErrFn)(ctx, sf, uimm16_1());
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    dup_val_inline(v);
    NEXT_TOS(v);
}

int64_t STENCIL_CC stencil_put_loc_check_s1(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    QjsJitVal old = vars[idx];
    if (UNLIKELY(qjs_val_tag(old) == 4)) {
        FLUSH_TOS();
        HELPER_1(RefErrFn)(ctx, sf, uimm16_1());
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    vars[idx] = TOS_VAL();
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_define_field_s1(STENCIL_ARGS) {
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(AtomOpFn)(ctx, sf, sp, (uint32_t)imm32_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT();
}

/* ==================== Monomorphic IC Specialized Stencils ==================== */

int64_t STENCIL_CC stencil_get_field_mono_s1(STENCIL_ARGS) {
    QjsJitVal obj = TOS_VAL();
    QjsJitIc *ic = (QjsJitIc *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
        if (LIKELY(sid == IMM64_0())) {
            QjsJitVal val = OBJ_PROP(p)[uimm16_0()].value;
            dup_val_inline(val);
            free_val_inline(ctx, obj, HELPER_1(FreeValFn));
            NEXT_TOS(val);
        }
        for (int k = 0; k < QJS_IC_SLOTS_JIT; k++) {
            QjsJitIcEntry *e = &ic->entries[k];
            if (e->shape_id == sid && LIKELY(e->proto_epoch == 0)) {
                QjsJitVal val = OBJ_PROP(p)[e->prop_idx].value;
                dup_val_inline(val);
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                NEXT_TOS(val);
            }
        }
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_put_field_mono_s1(STENCIL_ARGS) {
    QjsJitVal obj = sp[-1];
    QjsJitVal val = TOS_VAL();
    QjsJitIc *ic = (QjsJitIc *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
        if (LIKELY(sid == IMM64_0())) {
            QjsJitVal *slot = &OBJ_PROP(p)[uimm16_0()].value;
            QjsJitVal old = *slot;
            *slot = val;
            FreeValFn f = HELPER_1(FreeValFn);
            free_val_inline(ctx, old, f);
            free_val_inline(ctx, obj, f);
            sp--;
            NEXT();
        }
        for (int k = 0; k < QJS_IC_SLOTS_JIT; k++) {
            QjsJitIcEntry *e = &ic->entries[k];
            if (e->shape_id == sid) {
                QjsJitVal *slot = &OBJ_PROP(p)[e->prop_idx].value;
                QjsJitVal old = *slot;
                *slot = val;
                FreeValFn f = HELPER_1(FreeValFn);
                free_val_inline(ctx, old, f);
                free_val_inline(ctx, obj, f);
                sp--;
                NEXT();
            }
        }
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT();
}

int64_t STENCIL_CC stencil_push_this_get_field_mono(STENCIL_ARGS) {
    QjsJitVal obj = SF_JIT_THIS(sf);
    if (UNLIKELY(qjs_val_tag(obj) != QJS_TAG_OBJECT)) {
        SF_CUR_SP(sf) = sp;
        return (int64_t)uimm16_0() + 1;
    }
    void *p = qjs_val_ptr(obj);
    uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
    if (LIKELY(sid == IMM64_0())) {
        QjsJitVal val = OBJ_PROP(p)[uimm16_1()].value;
        dup_val_inline(val);
        sp[0] = val;
        sp++;
        NEXT();
    }
    QjsJitIc *ic = (QjsJitIc *)IMM64_1();
    for (int k = 0; k < QJS_IC_SLOTS_JIT; k++) {
        QjsJitIcEntry *e = &ic->entries[k];
        if (e->shape_id == sid && LIKELY(e->proto_epoch == 0)) {
            QjsJitVal val = OBJ_PROP(p)[e->prop_idx].value;
            dup_val_inline(val);
            sp[0] = val;
            sp++;
            NEXT();
        }
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    NEXT();
}

int64_t STENCIL_CC stencil_push_this_get_field_mono_tos(STENCIL_ARGS) {
    QjsJitVal obj = SF_JIT_THIS(sf);
    if (UNLIKELY(qjs_val_tag(obj) != QJS_TAG_OBJECT)) {
        SF_CUR_SP(sf) = sp;
        return (int64_t)uimm16_0() + 1;
    }
    void *p = qjs_val_ptr(obj);
    uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
    if (LIKELY(sid == IMM64_0())) {
        QjsJitVal val = OBJ_PROP(p)[uimm16_1()].value;
        dup_val_inline(val);
        NEXT_TOS(val);
    }
    QjsJitIc *ic = (QjsJitIc *)IMM64_1();
    for (int k = 0; k < QJS_IC_SLOTS_JIT; k++) {
        QjsJitIcEntry *e = &ic->entries[k];
        if (e->shape_id == sid && LIKELY(e->proto_epoch == 0)) {
            QjsJitVal val = OBJ_PROP(p)[e->prop_idx].value;
            dup_val_inline(val);
            NEXT_TOS(val);
        }
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_push_this_get_field_mono_s1(STENCIL_ARGS) {
    FLUSH_TOS();
    QjsJitVal obj = SF_JIT_THIS(sf);
    if (UNLIKELY(qjs_val_tag(obj) != QJS_TAG_OBJECT)) {
        SF_CUR_SP(sf) = sp;
        return (int64_t)uimm16_0() + 1;
    }
    void *p = qjs_val_ptr(obj);
    uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
    if (LIKELY(sid == IMM64_0())) {
        QjsJitVal val = OBJ_PROP(p)[uimm16_1()].value;
        dup_val_inline(val);
        NEXT_TOS(val);
    }
    QjsJitIc *ic = (QjsJitIc *)IMM64_1();
    for (int k = 0; k < QJS_IC_SLOTS_JIT; k++) {
        QjsJitIcEntry *e = &ic->entries[k];
        if (e->shape_id == sid && LIKELY(e->proto_epoch == 0)) {
            QjsJitVal val = OBJ_PROP(p)[e->prop_idx].value;
            dup_val_inline(val);
            NEXT_TOS(val);
        }
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_loc_get_field_mono(STENCIL_ARGS) {
    QjsJitVal obj = vars[uimm16_0()];
    QjsJitIc *ic = (QjsJitIc *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
        if (LIKELY(sid == IMM64_0())) {
            QjsJitVal val = OBJ_PROP(p)[uimm16_1()].value;
            dup_val_inline(val);
            sp[0] = val;
            sp++;
            NEXT();
        }
        for (int k = 0; k < QJS_IC_SLOTS_JIT; k++) {
            QjsJitIcEntry *e = &ic->entries[k];
            if (e->shape_id == sid && LIKELY(e->proto_epoch == 0)) {
                QjsJitVal val = OBJ_PROP(p)[e->prop_idx].value;
                dup_val_inline(val);
                sp[0] = val;
                sp++;
                NEXT();
            }
        }
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    NEXT();
}

int64_t STENCIL_CC stencil_get_loc_get_field_mono_tos(STENCIL_ARGS) {
    QjsJitVal obj = vars[uimm16_0()];
    QjsJitIc *ic = (QjsJitIc *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
        if (LIKELY(sid == IMM64_0())) {
            QjsJitVal val = OBJ_PROP(p)[uimm16_1()].value;
            dup_val_inline(val);
            NEXT_TOS(val);
        }
        for (int k = 0; k < QJS_IC_SLOTS_JIT; k++) {
            QjsJitIcEntry *e = &ic->entries[k];
            if (e->shape_id == sid && LIKELY(e->proto_epoch == 0)) {
                QjsJitVal val = OBJ_PROP(p)[e->prop_idx].value;
                dup_val_inline(val);
                NEXT_TOS(val);
            }
        }
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_loc_get_field_mono_s1(STENCIL_ARGS) {
    FLUSH_TOS();
    QjsJitVal obj = vars[uimm16_0()];
    QjsJitIc *ic = (QjsJitIc *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
        if (LIKELY(sid == IMM64_0())) {
            QjsJitVal val = OBJ_PROP(p)[uimm16_1()].value;
            dup_val_inline(val);
            NEXT_TOS(val);
        }
        for (int k = 0; k < QJS_IC_SLOTS_JIT; k++) {
            QjsJitIcEntry *e = &ic->entries[k];
            if (e->shape_id == sid && LIKELY(e->proto_epoch == 0)) {
                QjsJitVal val = OBJ_PROP(p)[e->prop_idx].value;
                dup_val_inline(val);
                NEXT_TOS(val);
            }
        }
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

/* ==================== Peephole Super-Stencils ==================== */

/* Helper macro for IC lookup without dup/free on receiver */
#define IC_LOOKUP_GET_FIELD_PUSH(p_expr, ic_expr, epoch_ptr_expr) do { \
    void *_p = (p_expr); \
    uint64_t _sid = SHAPE_ID(OBJ_SHAPE(_p)); \
    QjsJitIcEntry *_e = &(ic_expr)->entries[0]; \
    if (LIKELY(_e->shape_id == _sid)) { \
        QjsJitVal _val; \
        if (LIKELY(_e->proto_epoch == 0)) { \
            _val = OBJ_PROP(_p)[_e->prop_idx].value; \
            dup_val_inline(_val); \
            sp[0] = _val; sp++; \
            NEXT(); \
        } else if (LIKELY(_e->proto_epoch == *(epoch_ptr_expr))) { \
            _val = OBJ_PROP(_e->holder)[_e->prop_idx].value; \
            dup_val_inline(_val); \
            sp[0] = _val; sp++; \
            NEXT(); \
        } \
    } \
    for (int _k = 1; _k < QJS_IC_SLOTS_JIT; _k++) { \
        _e = &(ic_expr)->entries[_k]; \
        if (_e->shape_id == _sid) { \
            QjsJitVal _val; \
            if (LIKELY(_e->proto_epoch == 0)) { \
                _val = OBJ_PROP(_p)[_e->prop_idx].value; \
                dup_val_inline(_val); \
                sp[0] = _val; sp++; \
                NEXT(); \
            } else if (LIKELY(_e->proto_epoch == *(epoch_ptr_expr))) { \
                _val = OBJ_PROP(_e->holder)[_e->prop_idx].value; \
                dup_val_inline(_val); \
                sp[0] = _val; sp++; \
                NEXT(); \
            } \
        } \
    } \
} while (0)

#define IC_LOOKUP_GET_FIELD2_PUSH(obj_expr, ic_expr, epoch_ptr_expr) do { \
    void *_p = qjs_val_ptr(obj_expr); \
    uint64_t _sid = SHAPE_ID(OBJ_SHAPE(_p)); \
    QjsJitIcEntry *_e = &(ic_expr)->entries[0]; \
    if (LIKELY(_e->shape_id == _sid)) { \
        QjsJitVal _val; \
        if (LIKELY(_e->proto_epoch == 0)) { \
            _val = OBJ_PROP(_p)[_e->prop_idx].value; \
            dup_val_inline(obj_expr); \
            dup_val_inline(_val); \
            sp[0] = (obj_expr); sp[1] = _val; sp += 2; \
            NEXT(); \
        } else if (LIKELY(_e->proto_epoch == *(epoch_ptr_expr))) { \
            _val = OBJ_PROP(_e->holder)[_e->prop_idx].value; \
            dup_val_inline(obj_expr); \
            dup_val_inline(_val); \
            sp[0] = (obj_expr); sp[1] = _val; sp += 2; \
            NEXT(); \
        } \
    } \
    for (int _k = 1; _k < QJS_IC_SLOTS_JIT; _k++) { \
        _e = &(ic_expr)->entries[_k]; \
        if (_e->shape_id == _sid) { \
            QjsJitVal _val; \
            if (LIKELY(_e->proto_epoch == 0)) { \
                _val = OBJ_PROP(_p)[_e->prop_idx].value; \
                dup_val_inline(obj_expr); \
                dup_val_inline(_val); \
                sp[0] = (obj_expr); sp[1] = _val; sp += 2; \
                NEXT(); \
            } else if (LIKELY(_e->proto_epoch == *(epoch_ptr_expr))) { \
                _val = OBJ_PROP(_e->holder)[_e->prop_idx].value; \
                dup_val_inline(obj_expr); \
                dup_val_inline(_val); \
                sp[0] = (obj_expr); sp[1] = _val; sp += 2; \
                NEXT(); \
            } \
        } \
    } \
} while (0)

int64_t STENCIL_CC stencil_push_this_get_field(STENCIL_ARGS) {
    QjsJitVal obj = SF_JIT_THIS(sf);
    if (UNLIKELY(qjs_val_tag(obj) != QJS_TAG_OBJECT)) {
        SF_CUR_SP(sf) = sp;
        return (int64_t)uimm16_0() + 1;
    }
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    uint64_t *proto_epoch_ptr = (uint64_t *)IMM64_1();
    IC_LOOKUP_GET_FIELD_PUSH(qjs_val_ptr(obj), ic, proto_epoch_ptr);
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    NEXT();
}

int64_t STENCIL_CC stencil_get_loc_get_field(STENCIL_ARGS) {
    QjsJitVal obj = vars[uimm16_0()];
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    uint64_t *proto_epoch_ptr = (uint64_t *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        IC_LOOKUP_GET_FIELD_PUSH(qjs_val_ptr(obj), ic, proto_epoch_ptr);
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    NEXT();
}

int64_t STENCIL_CC stencil_get_arg_get_field(STENCIL_ARGS) {
    QjsJitVal obj = args[uimm16_0()];
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    uint64_t *proto_epoch_ptr = (uint64_t *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        IC_LOOKUP_GET_FIELD_PUSH(qjs_val_ptr(obj), ic, proto_epoch_ptr);
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    NEXT();
}

int64_t STENCIL_CC stencil_push_this_get_field2(STENCIL_ARGS) {
    QjsJitVal obj = SF_JIT_THIS(sf);
    if (UNLIKELY(qjs_val_tag(obj) != QJS_TAG_OBJECT)) {
        SF_CUR_SP(sf) = sp;
        return (int64_t)uimm16_0() + 1;
    }
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    uint64_t *proto_epoch_ptr = (uint64_t *)IMM64_1();
    IC_LOOKUP_GET_FIELD2_PUSH(obj, ic, proto_epoch_ptr);
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_get_loc_get_field2(STENCIL_ARGS) {
    QjsJitVal obj = vars[uimm16_0()];
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    uint64_t *proto_epoch_ptr = (uint64_t *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        IC_LOOKUP_GET_FIELD2_PUSH(obj, ic, proto_epoch_ptr);
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp;
        return -1;
    }
    sp++;
    NEXT();
}

int64_t STENCIL_CC stencil_get_loc_get_length(STENCIL_ARGS) {
    QjsJitVal obj = vars[uimm16_0()];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint16_t cid = OBJ_CLASS_ID(p);
        if (cid == QJS_CLASS_ARRAY) {
            QjsJitVal len_val = OBJ_PROP(p)[0].value;
            if (LIKELY(qjs_val_tag(len_val) == QJS_TAG_INT)) {
                sp[0] = len_val;
                sp++;
                NEXT();
            }
        } else if (cid >= 22 && cid <= 33 && (OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK)) {
            sp[0] = qjs_mk_i32((int32_t)OBJ_ARRAY_COUNT(p));
            sp++;
            NEXT();
        }
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(UnarySlowFn)(ctx, sf, sp, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    NEXT();
}

int64_t STENCIL_CC stencil_get_arg_get_length(STENCIL_ARGS) {
    QjsJitVal obj = args[uimm16_0()];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint16_t cid = OBJ_CLASS_ID(p);
        if (cid == QJS_CLASS_ARRAY) {
            QjsJitVal len_val = OBJ_PROP(p)[0].value;
            if (LIKELY(qjs_val_tag(len_val) == QJS_TAG_INT)) {
                sp[0] = len_val;
                sp++;
                NEXT();
            }
        } else if (cid >= 22 && cid <= 33 && (OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK)) {
            sp[0] = qjs_mk_i32((int32_t)OBJ_ARRAY_COUNT(p));
            sp++;
            NEXT();
        }
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(UnarySlowFn)(ctx, sf, sp, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    NEXT();
}

/* Fused relational comparison + conditional branch */
#define DEF_CMP_BRANCH_OP(name, op, br_name, take_if_true) \
int64_t STENCIL_CC stencil_##name##_##br_name(STENCIL_ARGS) { \
    int64_t t1 = qjs_val_tag(sp[-2]), t2 = qjs_val_tag(sp[-1]); \
    if (LIKELY((t1 | t2) == 0)) { \
        int r = (qjs_val_i32(sp[-2]) op qjs_val_i32(sp[-1])); \
        sp -= 2; \
        if (take_if_true ? r : !r) TARGET(); \
        NEXT(); \
    } \
    if (LIKELY((qjs_tag_is_f64(t1) || t1 == QJS_TAG_INT) && \
               (qjs_tag_is_f64(t2) || t2 == QJS_TAG_INT))) { \
        double a = (t1 == QJS_TAG_INT) ? (double)qjs_val_i32(sp[-2]) : qjs_val_f64(sp[-2]); \
        double b = (t2 == QJS_TAG_INT) ? (double)qjs_val_i32(sp[-1]) : qjs_val_f64(sp[-1]); \
        int r = (a op b); \
        sp -= 2; \
        if (take_if_true ? r : !r) TARGET(); \
        NEXT(); \
    } \
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) { \
        SF_CUR_SP(sf) = sp - 2; \
        return -1; \
    } \
    int r = qjs_val_i32(sp[-2]); \
    sp -= 2; \
    if (take_if_true ? r : !r) TARGET(); \
    NEXT(); \
}

DEF_CMP_BRANCH_OP(lt,  <,  if_false, 0)
DEF_CMP_BRANCH_OP(lt,  <,  if_true,  1)
DEF_CMP_BRANCH_OP(lte, <=, if_false, 0)
DEF_CMP_BRANCH_OP(lte, <=, if_true,  1)
DEF_CMP_BRANCH_OP(gt,  >,  if_false, 0)
DEF_CMP_BRANCH_OP(gt,  >,  if_true,  1)
DEF_CMP_BRANCH_OP(gte, >=, if_false, 0)
DEF_CMP_BRANCH_OP(gte, >=, if_true,  1)

#define DEF_EQ_BRANCH_OP(name, op, br_name, take_if_true) \
int64_t STENCIL_CC stencil_##name##_##br_name(STENCIL_ARGS) { \
    int64_t t1 = qjs_val_tag(sp[-2]), t2 = qjs_val_tag(sp[-1]); \
    if (LIKELY((t1 | t2) == 0)) { \
        int r = (qjs_val_i32(sp[-2]) op qjs_val_i32(sp[-1])); \
        sp -= 2; \
        if (take_if_true ? r : !r) TARGET(); \
        NEXT(); \
    } \
    if (LIKELY(t1 == QJS_TAG_OBJECT && t2 == QJS_TAG_OBJECT)) { \
        int r = (qjs_val_ptr(sp[-2]) op qjs_val_ptr(sp[-1])); \
        FreeValFn f = HELPER_1(FreeValFn); \
        free_val_inline(ctx, sp[-2], f); \
        free_val_inline(ctx, sp[-1], f); \
        sp -= 2; \
        if (take_if_true ? r : !r) TARGET(); \
        NEXT(); \
    } \
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) { \
        SF_CUR_SP(sf) = sp - 2; \
        return -1; \
    } \
    int r = qjs_val_i32(sp[-2]); \
    sp -= 2; \
    if (take_if_true ? r : !r) TARGET(); \
    NEXT(); \
}

DEF_EQ_BRANCH_OP(strict_eq,  ==, if_false, 0)
DEF_EQ_BRANCH_OP(strict_eq,  ==, if_true,  1)
DEF_EQ_BRANCH_OP(strict_neq, !=, if_false, 0)
DEF_EQ_BRANCH_OP(strict_neq, !=, if_true,  1)
DEF_EQ_BRANCH_OP(eq,         ==, if_false, 0)
DEF_EQ_BRANCH_OP(eq,         ==, if_true,  1)
DEF_EQ_BRANCH_OP(neq,        !=, if_false, 0)
DEF_EQ_BRANCH_OP(neq,        !=, if_true,  1)

/* Fused get_loc + get_array_el */
int64_t STENCIL_CC stencil_get_loc_get_array_el(STENCIL_ARGS) {
    QjsJitVal obj = sp[-1];
    QjsJitVal idx = vars[uimm16_0()];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT && qjs_val_tag(idx) == QJS_TAG_INT)) {
        void *p = qjs_val_ptr(obj);
        uint32_t i = (uint32_t)qjs_val_i32(idx);
        if (LIKELY((OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK) && i < OBJ_ARRAY_COUNT(p))) {
            uint16_t cid = OBJ_CLASS_ID(p);
            if (cid == QJS_CLASS_ARRAY) {
                QjsJitVal v = ((QjsJitVal *)OBJ_ARRAY_PTR(p))[i];
                dup_val_inline(v);
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp[-1] = v;
                NEXT();
            } else if (cid == QJS_CLASS_INT32_ARRAY) {
                int32_t iv = ((int32_t *)OBJ_ARRAY_PTR(p))[i];
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp[-1] = qjs_mk_i32(iv);
                NEXT();
            } else if (cid == QJS_CLASS_FLOAT64_ARRAY) {
                double dv = ((double *)OBJ_ARRAY_PTR(p))[i];
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp[-1] = qjs_mk_f64(dv);
                NEXT();
            }
        }
    }
    dup_val_inline(idx);
    sp[0] = idx;
    sp++;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

/* Fused get_loc + get_loc + get_array_el (zero dup/free on array!) */
int64_t STENCIL_CC stencil_get_loc_get_loc_get_array_el(STENCIL_ARGS) {
    QjsJitVal obj = vars[uimm16_0()];
    QjsJitVal idx = vars[uimm16_1()];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT && qjs_val_tag(idx) == QJS_TAG_INT)) {
        void *p = qjs_val_ptr(obj);
        uint32_t i = (uint32_t)qjs_val_i32(idx);
        if (LIKELY((OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK) && i < OBJ_ARRAY_COUNT(p))) {
            uint16_t cid = OBJ_CLASS_ID(p);
            if (cid == QJS_CLASS_ARRAY) {
                QjsJitVal v = ((QjsJitVal *)OBJ_ARRAY_PTR(p))[i];
                dup_val_inline(v);
                sp[0] = v;
                sp++;
                NEXT();
            } else if (cid == QJS_CLASS_INT32_ARRAY) {
                sp[0] = qjs_mk_i32(((int32_t *)OBJ_ARRAY_PTR(p))[i]);
                sp++;
                NEXT();
            } else if (cid == QJS_CLASS_FLOAT64_ARRAY) {
                sp[0] = qjs_mk_f64(((double *)OBJ_ARRAY_PTR(p))[i]);
                sp++;
                NEXT();
            }
        }
    }
    dup_val_inline(obj);
    dup_val_inline(idx);
    sp[0] = obj;
    sp[1] = idx;
    sp += 2;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, (uint32_t)IMM64_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

/* Fused get_arg + get_loc + get_array_el (zero dup/free on array!) */
int64_t STENCIL_CC stencil_get_arg_get_loc_get_array_el(STENCIL_ARGS) {
    QjsJitVal obj = args[uimm16_0()];
    QjsJitVal idx = vars[uimm16_1()];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT && qjs_val_tag(idx) == QJS_TAG_INT)) {
        void *p = qjs_val_ptr(obj);
        uint32_t i = (uint32_t)qjs_val_i32(idx);
        if (LIKELY((OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK) && i < OBJ_ARRAY_COUNT(p))) {
            uint16_t cid = OBJ_CLASS_ID(p);
            if (cid == QJS_CLASS_ARRAY) {
                QjsJitVal v = ((QjsJitVal *)OBJ_ARRAY_PTR(p))[i];
                dup_val_inline(v);
                sp[0] = v;
                sp++;
                NEXT();
            } else if (cid == QJS_CLASS_INT32_ARRAY) {
                sp[0] = qjs_mk_i32(((int32_t *)OBJ_ARRAY_PTR(p))[i]);
                sp++;
                NEXT();
            } else if (cid == QJS_CLASS_FLOAT64_ARRAY) {
                sp[0] = qjs_mk_f64(((double *)OBJ_ARRAY_PTR(p))[i]);
                sp++;
                NEXT();
            }
        }
    }
    dup_val_inline(obj);
    dup_val_inline(idx);
    sp[0] = obj;
    sp[1] = idx;
    sp += 2;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, (uint32_t)IMM64_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

/* Fused get_loc + push_i32 + add */
int64_t STENCIL_CC stencil_get_loc_push_i32_add(STENCIL_ARGS) {
    QjsJitVal v = vars[uimm16_0()];
    int32_t k = imm32_1();
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_INT)) {
        int32_t res;
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(v), k, &res))) {
            sp[0] = qjs_mk_i32(res);
            sp++;
            NEXT();
        }
        sp[0] = qjs_mk_f64((double)qjs_val_i32(v) + (double)k);
        sp++;
        NEXT();
    }
    if (LIKELY(qjs_val_is_f64(v))) {
        sp[0] = qjs_mk_f64(qjs_val_f64(v) + (double)k);
        sp++;
        NEXT();
    }
    dup_val_inline(v);
    sp[0] = v;
    sp[1] = qjs_mk_i32(k);
    sp += 2;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, (uint32_t)IMM64_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

/* Fused get_loc + push_i32 + sub */
int64_t STENCIL_CC stencil_get_loc_push_i32_sub(STENCIL_ARGS) {
    QjsJitVal v = vars[uimm16_0()];
    int32_t k = imm32_1();
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_INT)) {
        int32_t res;
        if (LIKELY(!__builtin_sub_overflow(qjs_val_i32(v), k, &res))) {
            sp[0] = qjs_mk_i32(res);
            sp++;
            NEXT();
        }
        sp[0] = qjs_mk_f64((double)qjs_val_i32(v) - (double)k);
        sp++;
        NEXT();
    }
    if (LIKELY(qjs_val_is_f64(v))) {
        sp[0] = qjs_mk_f64(qjs_val_f64(v) - (double)k);
        sp++;
        NEXT();
    }
    dup_val_inline(v);
    sp[0] = v;
    sp[1] = qjs_mk_i32(k);
    sp += 2;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, (uint32_t)IMM64_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

/* Fused push_i32 + add / and / or (in-place on sp[-1]) */
int64_t STENCIL_CC stencil_push_i32_add(STENCIL_ARGS) {
    int32_t k = imm32_0();
    int64_t t = qjs_val_tag(sp[-1]);
    if (LIKELY(t == QJS_TAG_INT)) {
        int32_t res;
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(sp[-1]), k, &res))) {
            sp[-1] = qjs_mk_i32(res);
            NEXT();
        }
        sp[-1] = qjs_mk_f64((double)qjs_val_i32(sp[-1]) + (double)k);
        NEXT();
    }
    if (LIKELY(qjs_tag_is_f64(t))) {
        sp[-1] = qjs_mk_f64(qjs_val_f64(sp[-1]) + (double)k);
        NEXT();
    }
    sp[0] = qjs_mk_i32(k);
    sp++;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_push_i32_and(STENCIL_ARGS) {
    int32_t k = imm32_0();
    if (LIKELY(qjs_val_tag(sp[-1]) == QJS_TAG_INT)) {
        sp[-1] = qjs_mk_i32(qjs_val_i32(sp[-1]) & k);
        NEXT();
    }
    sp[0] = qjs_mk_i32(k);
    sp++;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_push_i32_or(STENCIL_ARGS) {
    int32_t k = imm32_0();
    if (LIKELY(qjs_val_tag(sp[-1]) == QJS_TAG_INT)) {
        sp[-1] = qjs_mk_i32(qjs_val_i32(sp[-1]) | k);
        NEXT();
    }
    sp[0] = qjs_mk_i32(k);
    sp++;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp--;
    NEXT();
}

/* ==================== Top-of-Stack (TOS) Register Caching Stencils ==================== */

/* S1 -> S0: flush cached TOS to stack memory */
int64_t STENCIL_CC stencil_tos_flush(STENCIL_ARGS) {
    FLUSH_TOS();
    NEXT();
}

/* ---- S0 -> S1 Producers (load directly into TOS register) ---- */

int64_t STENCIL_CC stencil_push_i32_tos(STENCIL_ARGS) {
    NEXT_TOS_I32(imm32_0());
}

int64_t STENCIL_CC stencil_push_special_tos(STENCIL_ARGS) {
    NEXT_TOS_RAW((uint64_t)(uint32_t)imm32_0(), (int64_t)imm32_1());
}

int64_t STENCIL_CC stencil_push_const_tos(STENCIL_ARGS) {
    QjsJitVal v = cpool[(uint32_t)imm32_0()];
    dup_val_inline(v);
    NEXT_TOS(v);
}

int64_t STENCIL_CC stencil_get_loc_tos(STENCIL_ARGS) {
    QjsJitVal v = vars[uimm16_0()];
    dup_val_inline(v);
    NEXT_TOS(v);
}

int64_t STENCIL_CC stencil_get_arg_tos(STENCIL_ARGS) {
    QjsJitVal v = args[uimm16_0()];
    dup_val_inline(v);
    NEXT_TOS(v);
}

int64_t STENCIL_CC stencil_push_this_tos(STENCIL_ARGS) {
    QjsJitVal v = SF_JIT_THIS(sf);
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_OBJECT)) {
        dup_val_inline(v);
        NEXT_TOS(v);
    }
    SF_CUR_SP(sf) = sp;
    return (int64_t)uimm16_0() + 1;
}

int64_t STENCIL_CC stencil_get_var_ref_tos(STENCIL_ARGS) {
    void *vr = SF_JIT_VREFS(sf)[uimm16_0()];
    QjsJitVal v = *VR_PVALUE(vr);
    dup_val_inline(v);
    NEXT_TOS(v);
}

#define IC_LOOKUP_GET_FIELD_TOS(p_expr, ic_expr, epoch_ptr_expr) do { \
    void *_p = (p_expr); \
    uint64_t _sid = SHAPE_ID(OBJ_SHAPE(_p)); \
    QjsJitIcEntry *_e = &(ic_expr)->entries[0]; \
    if (LIKELY(_e->shape_id == _sid)) { \
        QjsJitVal _val; \
        if (LIKELY(_e->proto_epoch == 0)) { \
            _val = OBJ_PROP(_p)[_e->prop_idx].value; \
            dup_val_inline(_val); \
            NEXT_TOS(_val); \
        } else if (LIKELY(_e->proto_epoch == *(epoch_ptr_expr))) { \
            _val = OBJ_PROP(_e->holder)[_e->prop_idx].value; \
            dup_val_inline(_val); \
            NEXT_TOS(_val); \
        } \
    } \
    for (int _k = 1; _k < QJS_IC_SLOTS_JIT; _k++) { \
        _e = &(ic_expr)->entries[_k]; \
        if (_e->shape_id == _sid) { \
            QjsJitVal _val; \
            if (LIKELY(_e->proto_epoch == 0)) { \
                _val = OBJ_PROP(_p)[_e->prop_idx].value; \
                dup_val_inline(_val); \
                NEXT_TOS(_val); \
            } else if (LIKELY(_e->proto_epoch == *(epoch_ptr_expr))) { \
                _val = OBJ_PROP(_e->holder)[_e->prop_idx].value; \
                dup_val_inline(_val); \
                NEXT_TOS(_val); \
            } \
        } \
    } \
} while (0)

int64_t STENCIL_CC stencil_push_this_get_field_tos(STENCIL_ARGS) {
    QjsJitVal obj = SF_JIT_THIS(sf);
    if (UNLIKELY(qjs_val_tag(obj) != QJS_TAG_OBJECT)) {
        SF_CUR_SP(sf) = sp;
        return (int64_t)uimm16_0() + 1;
    }
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    uint64_t *proto_epoch_ptr = (uint64_t *)IMM64_1();
    IC_LOOKUP_GET_FIELD_TOS(qjs_val_ptr(obj), ic, proto_epoch_ptr);
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_loc_get_field_tos(STENCIL_ARGS) {
    QjsJitVal obj = vars[uimm16_0()];
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    uint64_t *proto_epoch_ptr = (uint64_t *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        IC_LOOKUP_GET_FIELD_TOS(qjs_val_ptr(obj), ic, proto_epoch_ptr);
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_arg_get_field_tos(STENCIL_ARGS) {
    QjsJitVal obj = args[uimm16_0()];
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    uint64_t *proto_epoch_ptr = (uint64_t *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        IC_LOOKUP_GET_FIELD_TOS(qjs_val_ptr(obj), ic, proto_epoch_ptr);
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_loc_get_length_tos(STENCIL_ARGS) {
    QjsJitVal obj = vars[uimm16_0()];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint16_t cid = OBJ_CLASS_ID(p);
        if (cid == QJS_CLASS_ARRAY) {
            QjsJitVal len_val = OBJ_PROP(p)[0].value;
            if (LIKELY(qjs_val_tag(len_val) == QJS_TAG_INT)) {
                NEXT_TOS(len_val);
            }
        } else if (cid >= 22 && cid <= 33 && (OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK)) {
            NEXT_TOS_I32((int32_t)OBJ_ARRAY_COUNT(p));
        }
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(UnarySlowFn)(ctx, sf, sp, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_arg_get_length_tos(STENCIL_ARGS) {
    QjsJitVal obj = args[uimm16_0()];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint16_t cid = OBJ_CLASS_ID(p);
        if (cid == QJS_CLASS_ARRAY) {
            QjsJitVal len_val = OBJ_PROP(p)[0].value;
            if (LIKELY(qjs_val_tag(len_val) == QJS_TAG_INT)) {
                NEXT_TOS(len_val);
            }
        } else if (cid >= 22 && cid <= 33 && (OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK)) {
            NEXT_TOS_I32((int32_t)OBJ_ARRAY_COUNT(p));
        }
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(UnarySlowFn)(ctx, sf, sp, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_loc_get_loc_get_array_el_tos(STENCIL_ARGS) {
    QjsJitVal obj = vars[uimm16_0()];
    QjsJitVal idx = vars[uimm16_1()];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT && qjs_val_tag(idx) == QJS_TAG_INT)) {
        void *p = qjs_val_ptr(obj);
        uint32_t i = (uint32_t)qjs_val_i32(idx);
        if (LIKELY((OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK) && i < OBJ_ARRAY_COUNT(p))) {
            uint16_t cid = OBJ_CLASS_ID(p);
            if (cid == QJS_CLASS_ARRAY) {
                QjsJitVal v = ((QjsJitVal *)OBJ_ARRAY_PTR(p))[i];
                dup_val_inline(v);
                NEXT_TOS(v);
            } else if (cid == QJS_CLASS_INT32_ARRAY) {
                NEXT_TOS_I32(((int32_t *)OBJ_ARRAY_PTR(p))[i]);
            } else if (cid == QJS_CLASS_FLOAT64_ARRAY) {
                NEXT_TOS_F64(((double *)OBJ_ARRAY_PTR(p))[i]);
            }
        }
    }
    dup_val_inline(obj);
    dup_val_inline(idx);
    sp[0] = obj;
    sp[1] = idx;
    sp += 2;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, (uint32_t)IMM64_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_arg_get_loc_get_array_el_tos(STENCIL_ARGS) {
    QjsJitVal obj = args[uimm16_0()];
    QjsJitVal idx = vars[uimm16_1()];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT && qjs_val_tag(idx) == QJS_TAG_INT)) {
        void *p = qjs_val_ptr(obj);
        uint32_t i = (uint32_t)qjs_val_i32(idx);
        if (LIKELY((OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK) && i < OBJ_ARRAY_COUNT(p))) {
            uint16_t cid = OBJ_CLASS_ID(p);
            if (cid == QJS_CLASS_ARRAY) {
                QjsJitVal v = ((QjsJitVal *)OBJ_ARRAY_PTR(p))[i];
                dup_val_inline(v);
                NEXT_TOS(v);
            } else if (cid == QJS_CLASS_INT32_ARRAY) {
                NEXT_TOS_I32(((int32_t *)OBJ_ARRAY_PTR(p))[i]);
            } else if (cid == QJS_CLASS_FLOAT64_ARRAY) {
                NEXT_TOS_F64(((double *)OBJ_ARRAY_PTR(p))[i]);
            }
        }
    }
    dup_val_inline(obj);
    dup_val_inline(idx);
    sp[0] = obj;
    sp[1] = idx;
    sp += 2;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, (uint32_t)IMM64_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_loc_push_i32_add_tos(STENCIL_ARGS) {
    QjsJitVal v = vars[uimm16_0()];
    int32_t k = imm32_1();
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_INT)) {
        int32_t res;
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(v), k, &res))) {
            NEXT_TOS_I32(res);
        }
        NEXT_TOS_F64((double)qjs_val_i32(v) + (double)k);
    }
    if (LIKELY(qjs_val_is_f64(v))) {
        NEXT_TOS_F64(qjs_val_f64(v) + (double)k);
    }
    dup_val_inline(v);
    sp[0] = v;
    sp[1] = qjs_mk_i32(k);
    sp += 2;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, (uint32_t)IMM64_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_loc_push_i32_sub_tos(STENCIL_ARGS) {
    QjsJitVal v = vars[uimm16_0()];
    int32_t k = imm32_1();
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_INT)) {
        int32_t res;
        if (LIKELY(!__builtin_sub_overflow(qjs_val_i32(v), k, &res))) {
            NEXT_TOS_I32(res);
        }
        NEXT_TOS_F64((double)qjs_val_i32(v) - (double)k);
    }
    if (LIKELY(qjs_val_is_f64(v))) {
        NEXT_TOS_F64(qjs_val_f64(v) - (double)k);
    }
    dup_val_inline(v);
    sp[0] = v;
    sp[1] = qjs_mk_i32(k);
    sp += 2;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, (uint32_t)IMM64_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

/* ---- S1 -> S1 Producers (flush prev TOS to sp[0], put new value in TOS) ---- */

int64_t STENCIL_CC stencil_push_i32_s1(STENCIL_ARGS) {
    FLUSH_TOS();
    NEXT_TOS_I32(imm32_0());
}

int64_t STENCIL_CC stencil_push_const_s1(STENCIL_ARGS) {
    FLUSH_TOS();
    QjsJitVal v = cpool[(uint32_t)imm32_0()];
    dup_val_inline(v);
    NEXT_TOS(v);
}

int64_t STENCIL_CC stencil_get_loc_s1(STENCIL_ARGS) {
    FLUSH_TOS();
    QjsJitVal v = vars[uimm16_0()];
    dup_val_inline(v);
    NEXT_TOS(v);
}

int64_t STENCIL_CC stencil_get_arg_s1(STENCIL_ARGS) {
    FLUSH_TOS();
    QjsJitVal v = args[uimm16_0()];
    dup_val_inline(v);
    NEXT_TOS(v);
}

int64_t STENCIL_CC stencil_get_loc_get_field_s1(STENCIL_ARGS) {
    FLUSH_TOS();
    QjsJitVal obj = vars[uimm16_0()];
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    uint64_t *proto_epoch_ptr = (uint64_t *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        IC_LOOKUP_GET_FIELD_TOS(qjs_val_ptr(obj), ic, proto_epoch_ptr);
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_push_this_get_field_s1(STENCIL_ARGS) {
    FLUSH_TOS();
    QjsJitVal obj = SF_JIT_THIS(sf);
    if (UNLIKELY(qjs_val_tag(obj) != QJS_TAG_OBJECT)) {
        SF_CUR_SP(sf) = sp;
        return (int64_t)uimm16_0() + 1;
    }
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    uint64_t *proto_epoch_ptr = (uint64_t *)IMM64_1();
    IC_LOOKUP_GET_FIELD_TOS(qjs_val_ptr(obj), ic, proto_epoch_ptr);
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_loc_get_length_s1(STENCIL_ARGS) {
    FLUSH_TOS();
    QjsJitVal obj = vars[uimm16_0()];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint16_t cid = OBJ_CLASS_ID(p);
        if (cid == QJS_CLASS_ARRAY) {
            QjsJitVal len_val = OBJ_PROP(p)[0].value;
            if (LIKELY(qjs_val_tag(len_val) == QJS_TAG_INT)) {
                NEXT_TOS(len_val);
            }
        } else if (cid >= 22 && cid <= 33 && (OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK)) {
            NEXT_TOS_I32((int32_t)OBJ_ARRAY_COUNT(p));
        }
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(UnarySlowFn)(ctx, sf, sp, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_arg_get_length_s1(STENCIL_ARGS) {
    FLUSH_TOS();
    QjsJitVal obj = args[uimm16_0()];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint16_t cid = OBJ_CLASS_ID(p);
        if (cid == QJS_CLASS_ARRAY) {
            QjsJitVal len_val = OBJ_PROP(p)[0].value;
            if (LIKELY(qjs_val_tag(len_val) == QJS_TAG_INT)) {
                NEXT_TOS(len_val);
            }
        } else if (cid >= 22 && cid <= 33 && (OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK)) {
            NEXT_TOS_I32((int32_t)OBJ_ARRAY_COUNT(p));
        }
    }
    dup_val_inline(obj);
    sp[0] = obj;
    sp++;
    if (UNLIKELY(HELPER_0(UnarySlowFn)(ctx, sf, sp, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_loc_get_loc_get_array_el_s1(STENCIL_ARGS) {
    FLUSH_TOS();
    QjsJitVal obj = vars[uimm16_0()];
    QjsJitVal idx = vars[uimm16_1()];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT && qjs_val_tag(idx) == QJS_TAG_INT)) {
        void *p = qjs_val_ptr(obj);
        uint32_t i = (uint32_t)qjs_val_i32(idx);
        if (LIKELY((OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK) && i < OBJ_ARRAY_COUNT(p))) {
            uint16_t cid = OBJ_CLASS_ID(p);
            if (cid == QJS_CLASS_ARRAY) {
                QjsJitVal v = ((QjsJitVal *)OBJ_ARRAY_PTR(p))[i];
                dup_val_inline(v);
                NEXT_TOS(v);
            } else if (cid == QJS_CLASS_INT32_ARRAY) {
                NEXT_TOS_I32(((int32_t *)OBJ_ARRAY_PTR(p))[i]);
            } else if (cid == QJS_CLASS_FLOAT64_ARRAY) {
                NEXT_TOS_F64(((double *)OBJ_ARRAY_PTR(p))[i]);
            }
        }
    }
    dup_val_inline(obj);
    dup_val_inline(idx);
    sp[0] = obj;
    sp[1] = idx;
    sp += 2;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, (uint32_t)IMM64_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_arg_get_loc_get_array_el_s1(STENCIL_ARGS) {
    FLUSH_TOS();
    QjsJitVal obj = args[uimm16_0()];
    QjsJitVal idx = vars[uimm16_1()];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT && qjs_val_tag(idx) == QJS_TAG_INT)) {
        void *p = qjs_val_ptr(obj);
        uint32_t i = (uint32_t)qjs_val_i32(idx);
        if (LIKELY((OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK) && i < OBJ_ARRAY_COUNT(p))) {
            uint16_t cid = OBJ_CLASS_ID(p);
            if (cid == QJS_CLASS_ARRAY) {
                QjsJitVal v = ((QjsJitVal *)OBJ_ARRAY_PTR(p))[i];
                dup_val_inline(v);
                NEXT_TOS(v);
            } else if (cid == QJS_CLASS_INT32_ARRAY) {
                NEXT_TOS_I32(((int32_t *)OBJ_ARRAY_PTR(p))[i]);
            } else if (cid == QJS_CLASS_FLOAT64_ARRAY) {
                NEXT_TOS_F64(((double *)OBJ_ARRAY_PTR(p))[i]);
            }
        }
    }
    dup_val_inline(obj);
    dup_val_inline(idx);
    sp[0] = obj;
    sp[1] = idx;
    sp += 2;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, (uint32_t)IMM64_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

/* ---- S1 -> S1 Binary & Unary Transformers ---- */

int64_t STENCIL_CC stencil_add_s1(STENCIL_ARGS) {
    QjsJitVal v1 = sp[-1];
    QjsJitVal v2 = TOS_VAL();
    int64_t t1 = qjs_val_tag(v1), t2 = qjs_val_tag(v2);
    if (LIKELY((t1 | t2) == 0)) {
        int32_t res;
        sp--;
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(v1), qjs_val_i32(v2), &res))) {
            NEXT_TOS_I32(res);
        }
        NEXT_TOS_F64((double)qjs_val_i32(v1) + (double)qjs_val_i32(v2));
    }
    if (LIKELY((qjs_tag_is_f64(t1) || t1 == QJS_TAG_INT) &&
               (qjs_tag_is_f64(t2) || t2 == QJS_TAG_INT))) {
        double a = (t1 == QJS_TAG_INT) ? (double)qjs_val_i32(v1) : qjs_val_f64(v1);
        double b = (t2 == QJS_TAG_INT) ? (double)qjs_val_i32(v2) : qjs_val_f64(v2);
        sp--;
        NEXT_TOS_F64(a + b);
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_sub_s1(STENCIL_ARGS) {
    QjsJitVal v1 = sp[-1];
    QjsJitVal v2 = TOS_VAL();
    int64_t t1 = qjs_val_tag(v1), t2 = qjs_val_tag(v2);
    if (LIKELY((t1 | t2) == 0)) {
        int32_t res;
        sp--;
        if (LIKELY(!__builtin_sub_overflow(qjs_val_i32(v1), qjs_val_i32(v2), &res))) {
            NEXT_TOS_I32(res);
        }
        NEXT_TOS_F64((double)qjs_val_i32(v1) - (double)qjs_val_i32(v2));
    }
    if (LIKELY((qjs_tag_is_f64(t1) || t1 == QJS_TAG_INT) &&
               (qjs_tag_is_f64(t2) || t2 == QJS_TAG_INT))) {
        double a = (t1 == QJS_TAG_INT) ? (double)qjs_val_i32(v1) : qjs_val_f64(v1);
        double b = (t2 == QJS_TAG_INT) ? (double)qjs_val_i32(v2) : qjs_val_f64(v2);
        sp--;
        NEXT_TOS_F64(a - b);
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_mul_s1(STENCIL_ARGS) {
    QjsJitVal v1 = sp[-1];
    QjsJitVal v2 = TOS_VAL();
    int64_t t1 = qjs_val_tag(v1), t2 = qjs_val_tag(v2);
    if (LIKELY((t1 | t2) == 0)) {
        int32_t a = qjs_val_i32(v1), b = qjs_val_i32(v2), res;
        sp--;
        if (LIKELY(!__builtin_mul_overflow(a, b, &res) && (res != 0 || (a >= 0 && b >= 0)))) {
            NEXT_TOS_I32(res);
        }
        NEXT_TOS_F64((double)a * (double)b);
    }
    if (LIKELY((qjs_tag_is_f64(t1) || t1 == QJS_TAG_INT) &&
               (qjs_tag_is_f64(t2) || t2 == QJS_TAG_INT))) {
        double a = (t1 == QJS_TAG_INT) ? (double)qjs_val_i32(v1) : qjs_val_f64(v1);
        double b = (t2 == QJS_TAG_INT) ? (double)qjs_val_i32(v2) : qjs_val_f64(v2);
        sp--;
        NEXT_TOS_F64(a * b);
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_div_s1(STENCIL_ARGS) {
    QjsJitVal v1 = sp[-1];
    QjsJitVal v2 = TOS_VAL();
    int64_t t1 = qjs_val_tag(v1), t2 = qjs_val_tag(v2);
    if (LIKELY((qjs_tag_is_f64(t1) || t1 == QJS_TAG_INT) &&
               (qjs_tag_is_f64(t2) || t2 == QJS_TAG_INT))) {
        double a = (t1 == QJS_TAG_INT) ? (double)qjs_val_i32(v1) : qjs_val_f64(v1);
        double b = (t2 == QJS_TAG_INT) ? (double)qjs_val_i32(v2) : qjs_val_f64(v2);
        sp--;
        NEXT_TOS_F64(a / b);
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_mod_s1(STENCIL_ARGS) {
    QjsJitVal v1 = sp[-1];
    QjsJitVal v2 = TOS_VAL();
    if (LIKELY((qjs_val_tag(v1) | qjs_val_tag(v2)) == 0)) {
        int32_t a = qjs_val_i32(v1), b = qjs_val_i32(v2);
        if (LIKELY(b > 0 && a >= 0)) {
            sp--;
            NEXT_TOS_I32(a % b);
        }
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

#define DEF_BIT_BINOP_S1(name, expr) \
int64_t STENCIL_CC stencil_##name##_s1(STENCIL_ARGS) { \
    QjsJitVal v1 = sp[-1]; \
    QjsJitVal v2 = TOS_VAL(); \
    if (LIKELY((qjs_val_tag(v1) | qjs_val_tag(v2)) == 0)) { \
        int32_t a = qjs_val_i32(v1), b = qjs_val_i32(v2); \
        sp--; \
        NEXT_TOS_I32((int32_t)(expr)); \
    } \
    FLUSH_TOS(); \
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) { \
        SF_CUR_SP(sf) = sp - 2; \
        return -1; \
    } \
    sp -= 2; \
    NEXT_TOS(sp[0]); \
}

DEF_BIT_BINOP_S1(shl, (uint32_t)a << (b & 31))
DEF_BIT_BINOP_S1(sar, a >> (b & 31))
DEF_BIT_BINOP_S1(and, a & b)
DEF_BIT_BINOP_S1(or,  a | b)
DEF_BIT_BINOP_S1(xor, a ^ b)

int64_t STENCIL_CC stencil_shr_s1(STENCIL_ARGS) {
    QjsJitVal v1 = sp[-1];
    QjsJitVal v2 = TOS_VAL();
    if (LIKELY((qjs_val_tag(v1) | qjs_val_tag(v2)) == 0)) {
        uint32_t r = (uint32_t)qjs_val_i32(v1) >> (qjs_val_i32(v2) & 31);
        sp--;
        if (LIKELY(r <= 0x7fffffffu)) {
            NEXT_TOS_I32((int32_t)r);
        }
        NEXT_TOS_F64((double)r);
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_push_i32_add_s1(STENCIL_ARGS) {
    QjsJitVal v = TOS_VAL();
    int32_t k = imm32_0();
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_INT)) {
        int32_t res;
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(v), k, &res))) {
            NEXT_TOS_I32(res);
        }
        NEXT_TOS_F64((double)qjs_val_i32(v) + (double)k);
    }
    if (LIKELY(qjs_val_is_f64(v))) {
        NEXT_TOS_F64(qjs_val_f64(v) + (double)k);
    }
    FLUSH_TOS();
    sp[0] = qjs_mk_i32(k);
    sp++;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_push_i32_and_s1(STENCIL_ARGS) {
    QjsJitVal v = TOS_VAL();
    int32_t k = imm32_0();
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_INT)) {
        NEXT_TOS_I32(qjs_val_i32(v) & k);
    }
    FLUSH_TOS();
    sp[0] = qjs_mk_i32(k);
    sp++;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_push_i32_or_s1(STENCIL_ARGS) {
    QjsJitVal v = TOS_VAL();
    int32_t k = imm32_0();
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_INT)) {
        NEXT_TOS_I32(qjs_val_i32(v) | k);
    }
    FLUSH_TOS();
    sp[0] = qjs_mk_i32(k);
    sp++;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_field_s1(STENCIL_ARGS) {
    QjsJitVal obj = TOS_VAL();
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    uint64_t *proto_epoch_ptr = (uint64_t *)IMM64_1();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
        QjsJitIcEntry *e = &ic->entries[0];
        if (LIKELY(e->shape_id == sid)) {
            QjsJitVal val;
            if (LIKELY(e->proto_epoch == 0)) {
                val = OBJ_PROP(p)[e->prop_idx].value;
                dup_val_inline(val);
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                NEXT_TOS(val);
            } else if (LIKELY(e->proto_epoch == *proto_epoch_ptr)) {
                val = OBJ_PROP(e->holder)[e->prop_idx].value;
                dup_val_inline(val);
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                NEXT_TOS(val);
            }
        }
        for (int k = 1; k < QJS_IC_SLOTS_JIT; k++) {
            e = &ic->entries[k];
            if (e->shape_id == sid) {
                QjsJitVal val;
                if (LIKELY(e->proto_epoch == 0)) {
                    val = OBJ_PROP(p)[e->prop_idx].value;
                    dup_val_inline(val);
                    free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                    NEXT_TOS(val);
                } else if (LIKELY(e->proto_epoch == *proto_epoch_ptr)) {
                    val = OBJ_PROP(e->holder)[e->prop_idx].value;
                    dup_val_inline(val);
                    free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                    NEXT_TOS(val);
                }
            }
        }
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_length_s1(STENCIL_ARGS) {
    QjsJitVal obj = TOS_VAL();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint16_t cid = OBJ_CLASS_ID(p);
        if (cid == QJS_CLASS_ARRAY) {
            QjsJitVal len_val = OBJ_PROP(p)[0].value;
            if (LIKELY(qjs_val_tag(len_val) == QJS_TAG_INT)) {
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                NEXT_TOS(len_val);
            }
        } else if (cid >= 22 && cid <= 33 && (OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK)) {
            uint32_t cnt = OBJ_ARRAY_COUNT(p);
            free_val_inline(ctx, obj, HELPER_1(FreeValFn));
            NEXT_TOS_I32((int32_t)cnt);
        }
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(UnarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_array_el_s1(STENCIL_ARGS) {
    QjsJitVal obj = sp[-1];
    QjsJitVal idx = TOS_VAL();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT && qjs_val_tag(idx) == QJS_TAG_INT)) {
        void *p = qjs_val_ptr(obj);
        uint32_t i = (uint32_t)qjs_val_i32(idx);
        if (LIKELY((OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK) && i < OBJ_ARRAY_COUNT(p))) {
            uint16_t cid = OBJ_CLASS_ID(p);
            if (cid == QJS_CLASS_ARRAY) {
                QjsJitVal v = ((QjsJitVal *)OBJ_ARRAY_PTR(p))[i];
                dup_val_inline(v);
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp--;
                NEXT_TOS(v);
            } else if (cid == QJS_CLASS_INT32_ARRAY) {
                int32_t iv = ((int32_t *)OBJ_ARRAY_PTR(p))[i];
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp--;
                NEXT_TOS_I32(iv);
            } else if (cid == QJS_CLASS_FLOAT64_ARRAY) {
                double dv = ((double *)OBJ_ARRAY_PTR(p))[i];
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp--;
                NEXT_TOS_F64(dv);
            }
        }
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_get_loc_get_array_el_s1(STENCIL_ARGS) {
    QjsJitVal obj = TOS_VAL();
    QjsJitVal idx = vars[uimm16_0()];
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT && qjs_val_tag(idx) == QJS_TAG_INT)) {
        void *p = qjs_val_ptr(obj);
        uint32_t i = (uint32_t)qjs_val_i32(idx);
        if (LIKELY((OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK) && i < OBJ_ARRAY_COUNT(p))) {
            uint16_t cid = OBJ_CLASS_ID(p);
            if (cid == QJS_CLASS_ARRAY) {
                QjsJitVal v = ((QjsJitVal *)OBJ_ARRAY_PTR(p))[i];
                dup_val_inline(v);
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                NEXT_TOS(v);
            } else if (cid == QJS_CLASS_INT32_ARRAY) {
                int32_t iv = ((int32_t *)OBJ_ARRAY_PTR(p))[i];
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                NEXT_TOS_I32(iv);
            } else if (cid == QJS_CLASS_FLOAT64_ARRAY) {
                double dv = ((double *)OBJ_ARRAY_PTR(p))[i];
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                NEXT_TOS_F64(dv);
            }
        }
    }
    FLUSH_TOS();
    dup_val_inline(idx);
    sp[0] = idx;
    sp++;
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_set_loc_s1(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    QjsJitVal v = TOS_VAL();
    QjsJitVal old = vars[idx];
    dup_val_inline(v);
    vars[idx] = v;
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_set_arg_s1(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    QjsJitVal v = TOS_VAL();
    QjsJitVal old = args[idx];
    dup_val_inline(v);
    args[idx] = v;
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_dup_s1(STENCIL_ARGS) {
    QjsJitVal v = TOS_VAL();
    FLUSH_TOS();
    dup_val_inline(v);
    NEXT_TOS(v);
}

int64_t STENCIL_CC stencil_lnot_s1(STENCIL_ARGS) {
    QjsJitVal v = TOS_VAL();
    int b;
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_BOOL || qjs_val_tag(v) == QJS_TAG_INT)) {
        b = (qjs_val_i32(v) != 0);
    } else if (qjs_val_tag(v) == QJS_TAG_UNDEFINED || qjs_val_tag(v) == QJS_TAG_NULL) {
        b = 0;
    } else {
        b = HELPER_0(ToBoolSlowFn)(ctx, v);
    }
    NEXT_TOS_RAW((uint64_t)(uint32_t)(!b), QJS_TAG_BOOL);
}

int64_t STENCIL_CC stencil_neg_s1(STENCIL_ARGS) {
    QjsJitVal v = TOS_VAL();
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_INT)) {
        int32_t x = qjs_val_i32(v);
        if (LIKELY(x != 0 && x != (-2147483647 - 1))) {
            NEXT_TOS_I32(-x);
        }
    } else if (qjs_val_is_f64(v)) {
        NEXT_TOS_F64(-qjs_val_f64(v));
    }
    FLUSH_TOS();
    SF_CUR_SP(sf) = sp;
    return (int64_t)uimm16_0() + 1;
}

int64_t STENCIL_CC stencil_not_s1(STENCIL_ARGS) {
    QjsJitVal v = TOS_VAL();
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_INT)) {
        NEXT_TOS_I32(~qjs_val_i32(v));
    }
    FLUSH_TOS();
    SF_CUR_SP(sf) = sp;
    return (int64_t)uimm16_0() + 1;
}

int64_t STENCIL_CC stencil_inc_s1(STENCIL_ARGS) {
    QjsJitVal v = TOS_VAL();
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_INT)) {
        int32_t res;
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(v), 1, &res))) {
            NEXT_TOS_I32(res);
        }
        NEXT_TOS_RAW(0x41e0000000000000ULL, QJS_TAG_FLOAT64);
    }
    FLUSH_TOS();
    SF_CUR_SP(sf) = sp;
    return (int64_t)uimm16_0() + 1;
}

int64_t STENCIL_CC stencil_dec_s1(STENCIL_ARGS) {
    QjsJitVal v = TOS_VAL();
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_INT)) {
        int32_t res;
        if (LIKELY(!__builtin_sub_overflow(qjs_val_i32(v), 1, &res))) {
            NEXT_TOS_I32(res);
        }
        NEXT_TOS_RAW(0xc1e0000000200000ULL, QJS_TAG_FLOAT64);
    }
    FLUSH_TOS();
    SF_CUR_SP(sf) = sp;
    return (int64_t)uimm16_0() + 1;
}

/* ---- S1 -> S0 Consumers (consume TOS directly from register) ---- */

int64_t STENCIL_CC stencil_return_s1(STENCIL_ARGS) {
    SF_JIT_RET(sf) = TOS_VAL();
    SF_CUR_SP(sf) = sp;
    return 0;
}

int64_t STENCIL_CC stencil_put_loc_s1(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    QjsJitVal old = vars[idx];
    vars[idx] = TOS_VAL();
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_put_arg_s1(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    QjsJitVal old = args[idx];
    args[idx] = TOS_VAL();
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_put_var_ref_s1(STENCIL_ARGS) {
    void *vr = SF_JIT_VREFS(sf)[uimm16_0()];
    QjsJitVal *slot = VR_PVALUE(vr);
    QjsJitVal old = *slot;
    *slot = TOS_VAL();
    free_val_inline(ctx, old, HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_add_loc_s1(STENCIL_ARGS) {
    uint32_t idx = uimm16_0();
    QjsJitVal v2 = TOS_VAL();
    int64_t t1 = qjs_val_tag(vars[idx]), t2 = qjs_val_tag(v2);
    if (LIKELY((t1 | t2) == 0)) {
        int32_t res;
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(vars[idx]), qjs_val_i32(v2), &res))) {
            vars[idx] = qjs_mk_i32(res);
            NEXT();
        }
        vars[idx] = qjs_mk_f64((double)qjs_val_i32(vars[idx]) + (double)qjs_val_i32(v2));
        NEXT();
    }
    if (LIKELY((qjs_tag_is_f64(t1) || t1 == QJS_TAG_INT) &&
               (qjs_tag_is_f64(t2) || t2 == QJS_TAG_INT))) {
        double a = (t1 == QJS_TAG_INT) ? (double)qjs_val_i32(vars[idx]) : qjs_val_f64(vars[idx]);
        double b = (t2 == QJS_TAG_INT) ? (double)qjs_val_i32(v2) : qjs_val_f64(v2);
        vars[idx] = qjs_mk_f64(a + b);
        NEXT();
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(AddLocSlowFn)(ctx, sf, sp, idx, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - 1;
        return -1;
    }
    sp--;
    NEXT();
}

int64_t STENCIL_CC stencil_call_tos(STENCIL_ARGS) {
    uint32_t argc = uimm16_0();
    QjsJitVal *call_argv = sp - argc;
    QjsJitVal func_obj = call_argv[-1];
    if (LIKELY(qjs_val_tag(func_obj) == QJS_TAG_OBJECT)) {
        void *fp = qjs_val_ptr(func_obj);
        if (LIKELY(OBJ_CLASS_ID(fp) == QJS_CLASS_BYTECODE_FUNCTION)) {
            void *bc = OBJ_FUNC_BC(fp);
            uint8_t flags = BC_JIT_FLAGS(bc);
            if (LIKELY((flags & QJS_JIT_FLAG_LEAF_CALL) &&
                       !(flags & QJS_JIT_FLAG_NEEDS_OBJ_THIS) &&
                       argc >= (uint32_t)BC_ARG_COUNT(bc) &&
                       BC_REALM(bc) == ctx)) {
                uint8_t mini_sf[96];
                QjsJitVal mini_stack[8];
                uint32_t var_count = BC_VAR_COUNT(bc);
                SF_CUR_FUNC(mini_sf) = func_obj;
                SF_JIT_THIS(mini_sf) = QJS_VAL_UNDEFINED;
                if (var_count > 0) mini_stack[0] = QJS_VAL_UNDEFINED;
                if (var_count > 1) mini_stack[1] = QJS_VAL_UNDEFINED;
                int64_t res = ((LeafEntryFn)BC_JIT_ENTRY(bc))(
                    ctx, mini_sf, mini_stack + var_count, mini_stack, call_argv,
                    BC_CPOOL(bc), 0, QJS_VAL_UNDEFINED, QJS_VAL_UNDEFINED);
                FreeValFn f = HELPER_1(FreeValFn);
                if (var_count > 0) free_val_inline(ctx, mini_stack[0], f);
                if (var_count > 1) free_val_inline(ctx, mini_stack[1], f);
                free_val_inline(ctx, func_obj, f);
                for (uint32_t i = 0; i < argc; i++)
                    free_val_inline(ctx, call_argv[i], f);
                sp -= (argc + 1);
                if (UNLIKELY(res < 0)) {
                    QjsJitVal *end_sp = SF_CUR_SP(mini_sf);
                    for (QjsJitVal *pv = mini_stack + var_count; pv < end_sp; pv++)
                        free_val_inline(ctx, *pv, f);
                    SF_CUR_SP(sf) = sp;
                    return -1;
                }
                NEXT_TOS(SF_JIT_RET(mini_sf));
            }
        }
    }
    if (UNLIKELY(HELPER_0(CallHelperFn)(ctx, sf, sp, argc, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - argc - 1;
        return -1;
    }
    sp -= (argc + 1);
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_call_method_tos(STENCIL_ARGS) {
    uint32_t argc = uimm16_0();
    QjsJitVal *call_argv = sp - argc;
    QjsJitVal func_obj = call_argv[-1];
    QjsJitVal this_obj = call_argv[-2];
    if (LIKELY(qjs_val_tag(func_obj) == QJS_TAG_OBJECT)) {
        void *fp = qjs_val_ptr(func_obj);
        if (LIKELY(OBJ_CLASS_ID(fp) == QJS_CLASS_BYTECODE_FUNCTION)) {
            void *bc = OBJ_FUNC_BC(fp);
            uint8_t flags = BC_JIT_FLAGS(bc);
            if (LIKELY((flags & QJS_JIT_FLAG_LEAF_CALL) &&
                       argc >= (uint32_t)BC_ARG_COUNT(bc) &&
                       BC_REALM(bc) == ctx &&
                       (!(flags & QJS_JIT_FLAG_NEEDS_OBJ_THIS) || qjs_val_tag(this_obj) == QJS_TAG_OBJECT))) {
                uint8_t mini_sf[96];
                QjsJitVal mini_stack[8];
                uint32_t var_count = BC_VAR_COUNT(bc);
                SF_CUR_FUNC(mini_sf) = func_obj;
                SF_JIT_THIS(mini_sf) = this_obj;
                if (var_count > 0) mini_stack[0] = QJS_VAL_UNDEFINED;
                if (var_count > 1) mini_stack[1] = QJS_VAL_UNDEFINED;
                int64_t res = ((LeafEntryFn)BC_JIT_ENTRY(bc))(
                    ctx, mini_sf, mini_stack + var_count, mini_stack, call_argv,
                    BC_CPOOL(bc), 0, QJS_VAL_UNDEFINED, QJS_VAL_UNDEFINED);
                FreeValFn f = HELPER_1(FreeValFn);
                if (var_count > 0) free_val_inline(ctx, mini_stack[0], f);
                if (var_count > 1) free_val_inline(ctx, mini_stack[1], f);
                free_val_inline(ctx, this_obj, f);
                free_val_inline(ctx, func_obj, f);
                for (uint32_t i = 0; i < argc; i++)
                    free_val_inline(ctx, call_argv[i], f);
                sp -= (argc + 2);
                if (UNLIKELY(res < 0)) {
                    QjsJitVal *end_sp = SF_CUR_SP(mini_sf);
                    for (QjsJitVal *pv = mini_stack + var_count; pv < end_sp; pv++)
                        free_val_inline(ctx, *pv, f);
                    SF_CUR_SP(sf) = sp;
                    return -1;
                }
                NEXT_TOS(SF_JIT_RET(mini_sf));
            }
        }
    }
    if (UNLIKELY(HELPER_0(CallHelperFn)(ctx, sf, sp, argc, uimm16_1()) < 0)) {
        SF_CUR_SP(sf) = sp - argc - 2;
        return -1;
    }
    sp -= (argc + 2);
    NEXT_TOS(sp[0]);
}

int64_t STENCIL_CC stencil_drop_s1(STENCIL_ARGS) {
    free_val_inline(ctx, TOS_VAL(), HELPER_0(FreeValFn));
    NEXT();
}

int64_t STENCIL_CC stencil_put_field_s1(STENCIL_ARGS) {
    QjsJitVal obj = sp[-1];
    QjsJitVal val = TOS_VAL();
    QjsJitIc *ic = (QjsJitIc *)IMM64_0();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT)) {
        void *p = qjs_val_ptr(obj);
        uint64_t sid = SHAPE_ID(OBJ_SHAPE(p));
        QjsJitIcEntry *e = &ic->entries[0];
        if (LIKELY(e->shape_id == sid)) {
            QjsJitVal *slot = &OBJ_PROP(p)[e->prop_idx].value;
            QjsJitVal old = *slot;
            *slot = val;
            FreeValFn f = HELPER_1(FreeValFn);
            free_val_inline(ctx, old, f);
            free_val_inline(ctx, obj, f);
            sp--;
            NEXT();
        }
        for (int k = 1; k < QJS_IC_SLOTS_JIT; k++) {
            e = &ic->entries[k];
            if (e->shape_id == sid) {
                QjsJitVal *slot = &OBJ_PROP(p)[e->prop_idx].value;
                QjsJitVal old = *slot;
                *slot = val;
                FreeValFn f = HELPER_1(FreeValFn);
                free_val_inline(ctx, old, f);
                free_val_inline(ctx, obj, f);
                sp--;
                NEXT();
            }
        }
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, ic) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    sp -= 2;
    NEXT();
}

int64_t STENCIL_CC stencil_put_array_el_s1(STENCIL_ARGS) {
    QjsJitVal obj = sp[-2];
    QjsJitVal idx = sp[-1];
    QjsJitVal val = TOS_VAL();
    if (LIKELY(qjs_val_tag(obj) == QJS_TAG_OBJECT && qjs_val_tag(idx) == QJS_TAG_INT)) {
        void *p = qjs_val_ptr(obj);
        uint32_t i = (uint32_t)qjs_val_i32(idx);
        if (LIKELY((OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK) && i < OBJ_ARRAY_COUNT(p))) {
            uint16_t cid = OBJ_CLASS_ID(p);
            if (cid == QJS_CLASS_ARRAY) {
                QjsJitVal *slot = &((QjsJitVal *)OBJ_ARRAY_PTR(p))[i];
                QjsJitVal old = *slot;
                *slot = val;
                FreeValFn f = HELPER_1(FreeValFn);
                free_val_inline(ctx, old, f);
                free_val_inline(ctx, obj, f);
                sp -= 2;
                NEXT();
            } else if (cid == QJS_CLASS_INT32_ARRAY && qjs_val_tag(val) == QJS_TAG_INT) {
                ((int32_t *)OBJ_ARRAY_PTR(p))[i] = qjs_val_i32(val);
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp -= 2;
                NEXT();
            } else if (cid == QJS_CLASS_FLOAT64_ARRAY && (qjs_val_is_f64(val) || qjs_val_tag(val) == QJS_TAG_INT)) {
                ((double *)OBJ_ARRAY_PTR(p))[i] = (qjs_val_tag(val) == QJS_TAG_INT) ? (double)qjs_val_i32(val) : qjs_val_f64(val);
                free_val_inline(ctx, obj, HELPER_1(FreeValFn));
                sp -= 2;
                NEXT();
            }
        }
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 3;
        return -1;
    }
    sp -= 3;
    NEXT();
}

int64_t STENCIL_CC stencil_if_false_s1(STENCIL_ARGS) {
    QjsJitVal v = TOS_VAL();
    int b;
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_BOOL || qjs_val_tag(v) == QJS_TAG_INT)) {
        b = (qjs_val_i32(v) != 0);
    } else if (qjs_val_tag(v) == QJS_TAG_UNDEFINED || qjs_val_tag(v) == QJS_TAG_NULL) {
        b = 0;
    } else {
        b = HELPER_0(ToBoolSlowFn)(ctx, v);
    }
    if (!b) TARGET();
    NEXT();
}

int64_t STENCIL_CC stencil_if_true_s1(STENCIL_ARGS) {
    QjsJitVal v = TOS_VAL();
    int b;
    if (LIKELY(qjs_val_tag(v) == QJS_TAG_BOOL || qjs_val_tag(v) == QJS_TAG_INT)) {
        b = (qjs_val_i32(v) != 0);
    } else if (qjs_val_tag(v) == QJS_TAG_UNDEFINED || qjs_val_tag(v) == QJS_TAG_NULL) {
        b = 0;
    } else {
        b = HELPER_0(ToBoolSlowFn)(ctx, v);
    }
    if (b) TARGET();
    NEXT();
}

#define DEF_CMP_BRANCH_OP_S1(name, op, br_name, take_if_true) \
int64_t STENCIL_CC stencil_##name##_##br_name##_s1(STENCIL_ARGS) { \
    QjsJitVal v1 = sp[-1]; \
    QjsJitVal v2 = TOS_VAL(); \
    int64_t t1 = qjs_val_tag(v1), t2 = qjs_val_tag(v2); \
    if (LIKELY((t1 | t2) == 0)) { \
        int r = (qjs_val_i32(v1) op qjs_val_i32(v2)); \
        sp--; \
        if (take_if_true ? r : !r) TARGET(); \
        NEXT(); \
    } \
    if (LIKELY((qjs_tag_is_f64(t1) || t1 == QJS_TAG_INT) && \
               (qjs_tag_is_f64(t2) || t2 == QJS_TAG_INT))) { \
        double a = (t1 == QJS_TAG_INT) ? (double)qjs_val_i32(v1) : qjs_val_f64(v1); \
        double b = (t2 == QJS_TAG_INT) ? (double)qjs_val_i32(v2) : qjs_val_f64(v2); \
        int r = (a op b); \
        sp--; \
        if (take_if_true ? r : !r) TARGET(); \
        NEXT(); \
    } \
    FLUSH_TOS(); \
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) { \
        SF_CUR_SP(sf) = sp - 2; \
        return -1; \
    } \
    int r = qjs_val_i32(sp[-2]); \
    sp -= 2; \
    if (take_if_true ? r : !r) TARGET(); \
    NEXT(); \
}

DEF_CMP_BRANCH_OP_S1(lt,  <,  if_false, 0)
DEF_CMP_BRANCH_OP_S1(lt,  <,  if_true,  1)
DEF_CMP_BRANCH_OP_S1(lte, <=, if_false, 0)
DEF_CMP_BRANCH_OP_S1(lte, <=, if_true,  1)
DEF_CMP_BRANCH_OP_S1(gt,  >,  if_false, 0)
DEF_CMP_BRANCH_OP_S1(gt,  >,  if_true,  1)
DEF_CMP_BRANCH_OP_S1(gte, >=, if_false, 0)
DEF_CMP_BRANCH_OP_S1(gte, >=, if_true,  1)

#define DEF_EQ_BRANCH_OP_S1(name, op, br_name, take_if_true) \
int64_t STENCIL_CC stencil_##name##_##br_name##_s1(STENCIL_ARGS) { \
    QjsJitVal v1 = sp[-1]; \
    QjsJitVal v2 = TOS_VAL(); \
    int64_t t1 = qjs_val_tag(v1), t2 = qjs_val_tag(v2); \
    if (LIKELY((t1 | t2) == 0)) { \
        int r = (qjs_val_i32(v1) op qjs_val_i32(v2)); \
        sp--; \
        if (take_if_true ? r : !r) TARGET(); \
        NEXT(); \
    } \
    if (LIKELY(t1 == QJS_TAG_OBJECT && t2 == QJS_TAG_OBJECT)) { \
        int r = (qjs_val_ptr(v1) op qjs_val_ptr(v2)); \
        FreeValFn f = HELPER_1(FreeValFn); \
        free_val_inline(ctx, v1, f); \
        free_val_inline(ctx, v2, f); \
        sp--; \
        if (take_if_true ? r : !r) TARGET(); \
        NEXT(); \
    } \
    FLUSH_TOS(); \
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) { \
        SF_CUR_SP(sf) = sp - 2; \
        return -1; \
    } \
    int r = qjs_val_i32(sp[-2]); \
    sp -= 2; \
    if (take_if_true ? r : !r) TARGET(); \
    NEXT(); \
}

DEF_EQ_BRANCH_OP_S1(strict_eq,  ==, if_false, 0)
DEF_EQ_BRANCH_OP_S1(strict_eq,  ==, if_true,  1)
DEF_EQ_BRANCH_OP_S1(strict_neq, !=, if_false, 0)
DEF_EQ_BRANCH_OP_S1(strict_neq, !=, if_true,  1)
DEF_EQ_BRANCH_OP_S1(eq,         ==, if_false, 0)
DEF_EQ_BRANCH_OP_S1(eq,         ==, if_true,  1)
DEF_EQ_BRANCH_OP_S1(neq,        !=, if_false, 0)
DEF_EQ_BRANCH_OP_S1(neq,        !=, if_true,  1)

/* ==================== Unboxed Hot-Loop Stencils (S0 -> S0) ==================== */

#define QJS_UNBOXED_CHUNK 65536u

/* Unboxed Int32Array / Uint8Array reduction: for (i; i < a.length; i++) s = (s + a[i]) | 0; */
int64_t STENCIL_CC stencil_loop_ta_i32_sum(STENCIL_ARGS) {
    void *volatile *int_handler_ptr = (void *volatile *)IMM64_0();
    if (UNLIKELY(*int_handler_ptr != NULL))
        NEXT();
    uint32_t packed0 = (uint32_t)imm32_0();
    uint32_t packed1 = (uint32_t)imm32_1();
    uint32_t i_idx = packed0 & 0xffffu;
    uint32_t s_idx = packed0 >> 16;
    uint32_t arr_idx = packed1 & 0xffffu;
    uint32_t arr_is_arg = packed1 >> 16;
    QjsJitVal arr = arr_is_arg ? args[arr_idx] : vars[arr_idx];
    if (LIKELY(qjs_val_tag(arr) == QJS_TAG_OBJECT &&
               qjs_val_tag(vars[i_idx]) == QJS_TAG_INT &&
               qjs_val_tag(vars[s_idx]) == QJS_TAG_INT)) {
        void *p = qjs_val_ptr(arr);
        int32_t iv = qjs_val_i32(vars[i_idx]);
        if (LIKELY(iv >= 0 && (OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK))) {
            uint16_t cid = OBJ_CLASS_ID(p);
            uint32_t n = OBJ_ARRAY_COUNT(p);
            uint32_t u = (uint32_t)iv;
            uint32_t acc = (uint32_t)qjs_val_i32(vars[s_idx]);
            if (cid == QJS_CLASS_INT32_ARRAY) {
                const int32_t *data = (const int32_t *)OBJ_ARRAY_PTR(p);
                while (u < n) {
                    if (UNLIKELY(*int_handler_ptr != NULL)) {
                        vars[s_idx] = qjs_mk_i32((int32_t)acc);
                        vars[i_idx] = qjs_mk_i32((int32_t)u);
                        NEXT();
                    }
                    uint32_t end = u + QJS_UNBOXED_CHUNK;
                    if (end > n || end < u) end = n;
                    for (; u < end; u++)
                        acc += (uint32_t)data[u];
                }
                vars[s_idx] = qjs_mk_i32((int32_t)acc);
                vars[i_idx] = qjs_mk_i32((int32_t)u);
                TARGET();
            } else if (cid == QJS_CLASS_UINT8_ARRAY) {
                const uint8_t *data = (const uint8_t *)OBJ_ARRAY_PTR(p);
                while (u < n) {
                    if (UNLIKELY(*int_handler_ptr != NULL)) {
                        vars[s_idx] = qjs_mk_i32((int32_t)acc);
                        vars[i_idx] = qjs_mk_i32((int32_t)u);
                        NEXT();
                    }
                    uint32_t end = u + QJS_UNBOXED_CHUNK;
                    if (end > n || end < u) end = n;
                    for (; u < end; u++)
                        acc += (uint32_t)data[u];
                }
                vars[s_idx] = qjs_mk_i32((int32_t)acc);
                vars[i_idx] = qjs_mk_i32((int32_t)u);
                TARGET();
            }
        }
    }
    NEXT();
}

/* Unboxed Float64Array / Float32Array / Int32Array / Uint8Array sum: for (i; i < a.length; i++) s += a[i]; */
int64_t STENCIL_CC stencil_loop_ta_f64_sum(STENCIL_ARGS) {
    void *volatile *int_handler_ptr = (void *volatile *)IMM64_0();
    if (UNLIKELY(*int_handler_ptr != NULL))
        NEXT();
    uint32_t packed0 = (uint32_t)imm32_0();
    uint32_t packed1 = (uint32_t)imm32_1();
    uint32_t i_idx = packed0 & 0xffffu;
    uint32_t s_idx = packed0 >> 16;
    uint32_t arr_idx = packed1 & 0xffffu;
    uint32_t arr_is_arg = packed1 >> 16;
    QjsJitVal arr = arr_is_arg ? args[arr_idx] : vars[arr_idx];
    int64_t st = qjs_val_tag(vars[s_idx]);
    if (LIKELY(qjs_val_tag(arr) == QJS_TAG_OBJECT &&
               qjs_val_tag(vars[i_idx]) == QJS_TAG_INT &&
               (qjs_tag_is_f64(st) || st == QJS_TAG_INT))) {
        void *p = qjs_val_ptr(arr);
        int32_t iv = qjs_val_i32(vars[i_idx]);
        if (LIKELY(iv >= 0 && (OBJ_FLAGS2(p) & QJS_OBJ_FAST_ARRAY_MASK))) {
            uint16_t cid = OBJ_CLASS_ID(p);
            uint32_t n = OBJ_ARRAY_COUNT(p);
            uint32_t u = (uint32_t)iv;
            if (cid == QJS_CLASS_FLOAT64_ARRAY || cid == QJS_CLASS_FLOAT32_ARRAY ||
                cid == QJS_CLASS_INT32_ARRAY || cid == QJS_CLASS_UINT8_ARRAY) {
                if (u < n) {
                    double acc = (st == QJS_TAG_INT) ? (double)qjs_val_i32(vars[s_idx]) : qjs_val_f64(vars[s_idx]);
                    void *ptr = OBJ_ARRAY_PTR(p);
                    while (u < n) {
                        if (UNLIKELY(*int_handler_ptr != NULL)) {
                            vars[s_idx] = qjs_mk_f64(acc);
                            vars[i_idx] = qjs_mk_i32((int32_t)u);
                            NEXT();
                        }
                        uint32_t end = u + QJS_UNBOXED_CHUNK;
                        if (end > n || end < u) end = n;
                        if (cid == QJS_CLASS_FLOAT64_ARRAY) {
                            const double *data = (const double *)ptr;
                            for (; u < end; u++) acc += data[u];
                        } else if (cid == QJS_CLASS_FLOAT32_ARRAY) {
                            const float *data = (const float *)ptr;
                            for (; u < end; u++) acc += (double)data[u];
                        } else if (cid == QJS_CLASS_INT32_ARRAY) {
                            const int32_t *data = (const int32_t *)ptr;
                            for (; u < end; u++) acc += (double)data[u];
                        } else {
                            const uint8_t *data = (const uint8_t *)ptr;
                            for (; u < end; u++) acc += (double)data[u];
                        }
                    }
                    vars[s_idx] = qjs_mk_f64(acc);
                    vars[i_idx] = qjs_mk_i32((int32_t)u);
                }
                TARGET();
            }
        }
    }
    NEXT();
}

/* Unboxed 2-array dot product: for (i; i < a.length; i++) s += a[i] * b[i]; */
int64_t STENCIL_CC stencil_loop_ta_dot(STENCIL_ARGS) {
    void *volatile *int_handler_ptr = (void *volatile *)IMM64_0();
    if (UNLIKELY(*int_handler_ptr != NULL))
        NEXT();
    uint32_t packed0 = (uint32_t)imm32_0();
    uint32_t packed1 = (uint32_t)imm32_1();
    uint64_t packed2 = IMM64_1();
    uint32_t i_idx = packed0 & 0xffffu;
    uint32_t s_idx = packed0 >> 16;
    uint32_t a_idx = packed1 & 0xffffu;
    uint32_t a_is_arg = packed1 >> 16;
    uint32_t b_idx = (uint32_t)(packed2 & 0xffffu);
    uint32_t b_is_arg = (uint32_t)(packed2 >> 16);
    QjsJitVal arr_a = a_is_arg ? args[a_idx] : vars[a_idx];
    QjsJitVal arr_b = b_is_arg ? args[b_idx] : vars[b_idx];
    int64_t st = qjs_val_tag(vars[s_idx]);
    if (LIKELY(qjs_val_tag(arr_a) == QJS_TAG_OBJECT && qjs_val_tag(arr_b) == QJS_TAG_OBJECT &&
               qjs_val_tag(vars[i_idx]) == QJS_TAG_INT &&
               (qjs_tag_is_f64(st) || st == QJS_TAG_INT))) {
        void *pa = qjs_val_ptr(arr_a), *pb = qjs_val_ptr(arr_b);
        int32_t iv = qjs_val_i32(vars[i_idx]);
        if (LIKELY(iv >= 0 &&
                   (OBJ_FLAGS2(pa) & QJS_OBJ_FAST_ARRAY_MASK) &&
                   (OBJ_FLAGS2(pb) & QJS_OBJ_FAST_ARRAY_MASK))) {
            uint16_t ca = OBJ_CLASS_ID(pa), cb = OBJ_CLASS_ID(pb);
            uint32_t na = OBJ_ARRAY_COUNT(pa), nb = OBJ_ARRAY_COUNT(pb);
            uint32_t u = (uint32_t)iv;
            if (ca == cb && na <= nb &&
                (ca == QJS_CLASS_FLOAT64_ARRAY || ca == QJS_CLASS_FLOAT32_ARRAY || ca == QJS_CLASS_INT32_ARRAY)) {
                if (u < na) {
                    double acc = (st == QJS_TAG_INT) ? (double)qjs_val_i32(vars[s_idx]) : qjs_val_f64(vars[s_idx]);
                    void *da = OBJ_ARRAY_PTR(pa), *db = OBJ_ARRAY_PTR(pb);
                    while (u < na) {
                        if (UNLIKELY(*int_handler_ptr != NULL)) {
                            vars[s_idx] = qjs_mk_f64(acc);
                            vars[i_idx] = qjs_mk_i32((int32_t)u);
                            NEXT();
                        }
                        uint32_t end = u + QJS_UNBOXED_CHUNK;
                        if (end > na || end < u) end = na;
                        if (ca == QJS_CLASS_FLOAT64_ARRAY) {
                            const double *xa = (const double *)da, *xb = (const double *)db;
                            for (; u < end; u++) acc += xa[u] * xb[u];
                        } else if (ca == QJS_CLASS_FLOAT32_ARRAY) {
                            const float *xa = (const float *)da, *xb = (const float *)db;
                            for (; u < end; u++) acc += (double)xa[u] * (double)xb[u];
                        } else {
                            const int32_t *xa = (const int32_t *)da, *xb = (const int32_t *)db;
                            for (; u < end; u++) acc += (double)xa[u] * (double)xb[u];
                        }
                    }
                    vars[s_idx] = qjs_mk_f64(acc);
                    vars[i_idx] = qjs_mk_i32((int32_t)u);
                }
                TARGET();
            }
        }
    }
    NEXT();
}

/* Unboxed Float64 affine loop: for (i; i < lim; i++) s = s * c1 + c2; */
int64_t STENCIL_CC stencil_loop_f64_fma(STENCIL_ARGS) {
    void *volatile *int_handler_ptr = (void *volatile *)IMM64_0();
    if (UNLIKELY(*int_handler_ptr != NULL))
        NEXT();
    uint32_t packed0 = (uint32_t)imm32_0();
    uint32_t packed1 = (uint32_t)imm32_1();
    uint64_t lim_info = IMM64_1();
    uint32_t i_idx = packed0 & 0xffffu;
    uint32_t s_idx = packed0 >> 16;
    uint32_t c1_idx = packed1 & 0xffffu;
    uint32_t c2_idx = packed1 >> 16;
    uint32_t lim_kind = (uint32_t)(lim_info >> 32);
    int32_t lim_raw = (int32_t)(uint32_t)lim_info;

    int32_t lim;
    if (lim_kind == 2) {
        lim = lim_raw;
    } else {
        QjsJitVal lv = (lim_kind == 1) ? args[(uint32_t)lim_raw] : vars[(uint32_t)lim_raw];
        if (UNLIKELY(qjs_val_tag(lv) != QJS_TAG_INT))
            NEXT();
        lim = qjs_val_i32(lv);
    }

    int64_t st = qjs_val_tag(vars[s_idx]);
    QjsJitVal c1 = cpool[c1_idx];
    QjsJitVal c2 = cpool[c2_idx];
    if (LIKELY(qjs_val_tag(vars[i_idx]) == QJS_TAG_INT &&
               (qjs_tag_is_f64(st) || st == QJS_TAG_INT) &&
               (qjs_val_is_f64(c1) || qjs_val_tag(c1) == QJS_TAG_INT) &&
               (qjs_val_is_f64(c2) || qjs_val_tag(c2) == QJS_TAG_INT))) {
        int32_t iv = qjs_val_i32(vars[i_idx]);
        if (iv < lim) {
            double acc = (st == QJS_TAG_INT) ? (double)qjs_val_i32(vars[s_idx]) : qjs_val_f64(vars[s_idx]);
            double m = (qjs_val_tag(c1) == QJS_TAG_INT) ? (double)qjs_val_i32(c1) : qjs_val_f64(c1);
            double a = (qjs_val_tag(c2) == QJS_TAG_INT) ? (double)qjs_val_i32(c2) : qjs_val_f64(c2);
            while (iv < lim) {
                if (UNLIKELY(*int_handler_ptr != NULL)) {
                    vars[s_idx] = qjs_mk_f64(acc);
                    vars[i_idx] = qjs_mk_i32(iv);
                    NEXT();
                }
                int32_t rem = lim - iv;
                int32_t step = (rem > (int32_t)QJS_UNBOXED_CHUNK) ? (int32_t)QJS_UNBOXED_CHUNK : rem;
                int32_t end = iv + step;
                for (; iv < end; iv++)
                    acc = acc * m + a;
            }
            vars[s_idx] = qjs_mk_f64(acc);
            vars[i_idx] = qjs_mk_i32(iv);
        }
        TARGET();
    }
    NEXT();
}

/* Unboxed induction sum loop: for (i; i < lim; i++) s += i; */
int64_t STENCIL_CC stencil_loop_add_i(STENCIL_ARGS) {
    void *volatile *int_handler_ptr = (void *volatile *)IMM64_0();
    if (UNLIKELY(*int_handler_ptr != NULL))
        NEXT();
    uint32_t packed0 = (uint32_t)imm32_0();
    uint32_t i_idx = packed0 & 0xffffu;
    uint32_t s_idx = packed0 >> 16;
    int32_t lim_raw = imm32_1();
    uint32_t lim_kind = (uint32_t)IMM64_1();

    int32_t lim;
    if (lim_kind == 2) {
        lim = lim_raw;
    } else {
        QjsJitVal lv = (lim_kind == 1) ? args[(uint32_t)lim_raw] : vars[(uint32_t)lim_raw];
        if (UNLIKELY(qjs_val_tag(lv) != QJS_TAG_INT))
            NEXT();
        lim = qjs_val_i32(lv);
    }

    int64_t st = qjs_val_tag(vars[s_idx]);
    if (LIKELY(qjs_val_tag(vars[i_idx]) == QJS_TAG_INT &&
               (st == QJS_TAG_INT || qjs_tag_is_f64(st)))) {
        int32_t iv = qjs_val_i32(vars[i_idx]);
        if (iv < lim) {
            if (st == QJS_TAG_INT) {
                int32_t s32 = qjs_val_i32(vars[s_idx]);
                while (iv < lim) {
                    if (UNLIKELY(*int_handler_ptr != NULL)) {
                        vars[s_idx] = qjs_mk_i32(s32);
                        vars[i_idx] = qjs_mk_i32(iv);
                        NEXT();
                    }
                    int32_t rem = lim - iv;
                    int32_t step = (rem > (int32_t)QJS_UNBOXED_CHUNK) ? (int32_t)QJS_UNBOXED_CHUNK : rem;
                    int32_t end = iv + step;
                    while (iv < end) {
                        int32_t nxt;
                        if (UNLIKELY(__builtin_add_overflow(s32, iv, &nxt))) {
                            double sd = (double)s32;
                            while (iv < lim) {
                                if (UNLIKELY(*int_handler_ptr != NULL)) {
                                    vars[s_idx] = qjs_mk_f64(sd);
                                    vars[i_idx] = qjs_mk_i32(iv);
                                    NEXT();
                                }
                                int32_t r2 = lim - iv;
                                int32_t st2 = (r2 > (int32_t)QJS_UNBOXED_CHUNK) ? (int32_t)QJS_UNBOXED_CHUNK : r2;
                                int32_t e2 = iv + st2;
                                for (; iv < e2; iv++)
                                    sd += (double)iv;
                            }
                            vars[s_idx] = qjs_mk_f64(sd);
                            vars[i_idx] = qjs_mk_i32(iv);
                            TARGET();
                        }
                        s32 = nxt;
                        iv++;
                    }
                }
                vars[s_idx] = qjs_mk_i32(s32);
                vars[i_idx] = qjs_mk_i32(iv);
            } else {
                double sd = qjs_val_f64(vars[s_idx]);
                while (iv < lim) {
                    if (UNLIKELY(*int_handler_ptr != NULL)) {
                        vars[s_idx] = qjs_mk_f64(sd);
                        vars[i_idx] = qjs_mk_i32(iv);
                        NEXT();
                    }
                    int32_t rem = lim - iv;
                    int32_t step = (rem > (int32_t)QJS_UNBOXED_CHUNK) ? (int32_t)QJS_UNBOXED_CHUNK : rem;
                    int32_t end = iv + step;
                    for (; iv < end; iv++)
                        sd += (double)iv;
                }
                vars[s_idx] = qjs_mk_f64(sd);
                vars[i_idx] = qjs_mk_i32(iv);
            }
        }
        TARGET();
    }
    NEXT();
}


/* ==================== Milestone 2: Hot-Local Register Caching (rloc0/rloc1) & Type-Specialized Stencils ==================== */

#define DEF_RLOC_STENCILS(N, REG) \
int64_t STENCIL_CC stencil_get_rloc##N##_tos(STENCIL_ARGS) { \
    dup_val_inline(REG); \
    NEXT_TOS(REG); \
} \
int64_t STENCIL_CC stencil_get_rloc##N##_prim_tos(STENCIL_ARGS) { \
    NEXT_TOS(REG); \
} \
int64_t STENCIL_CC stencil_put_rloc##N##_tos(STENCIL_ARGS) { \
    QjsJitVal old = REG; \
    vars[N] = tos; \
    REG = tos; \
    free_val_inline(ctx, old, HELPER_0(FreeValFn)); \
    NEXT(); \
} \
int64_t STENCIL_CC stencil_put_rloc##N##_prim_tos(STENCIL_ARGS) { \
    vars[N] = tos; \
    REG = tos; \
    NEXT(); \
} \
int64_t STENCIL_CC stencil_set_rloc##N##_tos(STENCIL_ARGS) { \
    QjsJitVal old = REG; \
    dup_val_inline(tos); \
    vars[N] = tos; \
    REG = tos; \
    free_val_inline(ctx, old, HELPER_0(FreeValFn)); \
    NEXT(); \
} \
int64_t STENCIL_CC stencil_set_rloc##N##_prim_tos(STENCIL_ARGS) { \
    vars[N] = tos; \
    REG = tos; \
    NEXT(); \
} \
int64_t STENCIL_CC stencil_put_rloc##N(STENCIL_ARGS) { \
    QjsJitVal v = sp[-1]; \
    sp--; \
    QjsJitVal old = REG; \
    vars[N] = v; \
    REG = v; \
    free_val_inline(ctx, old, HELPER_0(FreeValFn)); \
    NEXT(); \
} \
int64_t STENCIL_CC stencil_set_rloc##N(STENCIL_ARGS) { \
    QjsJitVal v = sp[-1]; \
    QjsJitVal old = REG; \
    dup_val_inline(v); \
    vars[N] = v; \
    REG = v; \
    free_val_inline(ctx, old, HELPER_0(FreeValFn)); \
    NEXT(); \
} \
int64_t STENCIL_CC stencil_inc_rloc##N(STENCIL_ARGS) { \
    if (LIKELY(qjs_val_is_i32(REG))) { \
        int32_t res; \
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(REG), 1, &res))) { \
            REG = qjs_mk_i32(res); \
            vars[N] = REG; \
            NEXT(); \
        } \
        uint64_t ov = 0x41e0000000000000ULL + QJS_FLOAT64_ADDEND_64; \
        REG = ov; \
        vars[N] = ov; \
        NEXT(); \
    } \
    if (LIKELY(qjs_val_is_f64(REG))) { \
        uint64_t one_u = 0x3ff0000000000000ULL; \
        __asm__("" : "+r"(one_u)); \
        union { uint64_t u; double d; } _one = { .u = one_u }; \
        REG = qjs_mk_f64(qjs_val_f64(REG) + _one.d); \
        vars[N] = REG; \
        NEXT(); \
    } \
    if (UNLIKELY(HELPER_0(LocSlowFn)(ctx, sf, vars, N, uimm16_1()) < 0)) { \
        SF_CUR_SP(sf) = sp; \
        return -1; \
    } \
    REG = vars[N]; \
    NEXT(); \
} \
int64_t STENCIL_CC stencil_dec_rloc##N(STENCIL_ARGS) { \
    if (LIKELY(qjs_val_is_i32(REG))) { \
        int32_t res; \
        if (LIKELY(!__builtin_sub_overflow(qjs_val_i32(REG), 1, &res))) { \
            REG = qjs_mk_i32(res); \
            vars[N] = REG; \
            NEXT(); \
        } \
        uint64_t ov = 0xc1e0000000200000ULL + QJS_FLOAT64_ADDEND_64; \
        REG = ov; \
        vars[N] = ov; \
        NEXT(); \
    } \
    if (LIKELY(qjs_val_is_f64(REG))) { \
        uint64_t one_u = 0x3ff0000000000000ULL; \
        __asm__("" : "+r"(one_u)); \
        union { uint64_t u; double d; } _one = { .u = one_u }; \
        REG = qjs_mk_f64(qjs_val_f64(REG) - _one.d); \
        vars[N] = REG; \
        NEXT(); \
    } \
    if (UNLIKELY(HELPER_0(LocSlowFn)(ctx, sf, vars, N, uimm16_1()) < 0)) { \
        SF_CUR_SP(sf) = sp; \
        return -1; \
    } \
    REG = vars[N]; \
    NEXT(); \
} \
int64_t STENCIL_CC stencil_add_rloc##N##_tos(STENCIL_ARGS) { \
    int64_t t1 = qjs_val_tag(REG), t2 = qjs_val_tag(tos); \
    if (LIKELY((t1 | t2) == 0)) { \
        int32_t res; \
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(REG), qjs_val_i32(tos), &res))) { \
            REG = qjs_mk_i32(res); \
            vars[N] = REG; \
            NEXT(); \
        } \
        REG = qjs_mk_f64((double)qjs_val_i32(REG) + (double)qjs_val_i32(tos)); \
        vars[N] = REG; \
        NEXT(); \
    } \
    if (LIKELY((qjs_tag_is_f64(t1) || t1 == QJS_TAG_INT) && \
               (qjs_tag_is_f64(t2) || t2 == QJS_TAG_INT))) { \
        double a = (t1 == QJS_TAG_INT) ? (double)qjs_val_i32(REG) : qjs_val_f64(REG); \
        double b = (t2 == QJS_TAG_INT) ? (double)qjs_val_i32(tos) : qjs_val_f64(tos); \
        REG = qjs_mk_f64(a + b); \
        vars[N] = REG; \
        NEXT(); \
    } \
    FLUSH_TOS(); \
    if (UNLIKELY(HELPER_0(AddLocSlowFn)(ctx, sf, sp, N, uimm16_1()) < 0)) { \
        SF_CUR_SP(sf) = sp - 1; \
        return -1; \
    } \
    sp--; \
    REG = vars[N]; \
    NEXT(); \
} \
int64_t STENCIL_CC stencil_get_rloc##N##_field_mono_tos(STENCIL_ARGS) { \
    if (LIKELY(qjs_val_is_obj(REG))) { \
        void *p = qjs_val_ptr(REG); \
        uint64_t sid = SHAPE_ID(OBJ_SHAPE(p)); \
        if (LIKELY(sid == (uint64_t)IMM64_1())) { \
            QjsJitVal val = OBJ_PROP(p)[uimm16_0()].value; \
            dup_val_inline(val); \
            NEXT_TOS(val); \
        } \
        QjsJitIc *ic = (QjsJitIc *)IMM64_0(); \
        for (int k = 0; k < QJS_IC_SLOTS_JIT; k++) { \
            QjsJitIcEntry *e = &ic->entries[k]; \
            if (e->shape_id == sid && e->proto_epoch == 0) { \
                QjsJitVal val = OBJ_PROP(p)[e->prop_idx].value; \
                dup_val_inline(val); \
                NEXT_TOS(val); \
            } \
        } \
    } \
    dup_val_inline(REG); \
    sp[0] = REG; \
    sp++; \
    if (UNLIKELY(HELPER_0(FieldSlowFn)(ctx, sf, sp, (QjsJitIc *)IMM64_0()) < 0)) { \
        SF_CUR_SP(sf) = sp; \
        return -1; \
    } \
    QjsJitVal res = sp[-1]; \
    sp--; \
    NEXT_TOS(res); \
} \
int64_t STENCIL_CC stencil_get_rloc##N##_i32_add_tos(STENCIL_ARGS) { \
    int32_t k = imm32_1(); \
    if (LIKELY(qjs_val_is_i32(REG))) { \
        int32_t res; \
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(REG), k, &res))) { \
            NEXT_TOS_I32(res); \
        } \
        NEXT_TOS_F64((double)qjs_val_i32(REG) + (double)k); \
    } \
    if (LIKELY(qjs_val_is_f64(REG))) { \
        NEXT_TOS_F64(qjs_val_f64(REG) + (double)k); \
    } \
    dup_val_inline(REG); \
    sp[0] = REG; \
    sp[1] = qjs_mk_i32(k); \
    sp += 2; \
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, (uint32_t)IMM64_0()) < 0)) { \
        SF_CUR_SP(sf) = sp - 2; \
        return -1; \
    } \
    QjsJitVal res = sp[-2]; \
    sp -= 2; \
    NEXT_TOS(res); \
}

DEF_RLOC_STENCILS(0, rloc0)
DEF_RLOC_STENCILS(1, rloc1)

/* Type-specialized RC-free local access & branch stencils */

int64_t STENCIL_CC stencil_get_loc_prim_tos(STENCIL_ARGS) {
    NEXT_TOS(vars[uimm16_0()]);
}

int64_t STENCIL_CC stencil_put_loc_prim_tos(STENCIL_ARGS) {
    vars[uimm16_0()] = tos;
    NEXT();
}

int64_t STENCIL_CC stencil_set_loc_prim_tos(STENCIL_ARGS) {
    vars[uimm16_0()] = tos;
    NEXT();
}

int64_t STENCIL_CC stencil_if_false_i32_tos(STENCIL_ARGS) {
    if (qjs_val_i32(tos) == 0) {
        TARGET();
    }
    NEXT();
}

int64_t STENCIL_CC stencil_if_true_i32_tos(STENCIL_ARGS) {
    if (qjs_val_i32(tos) != 0) {
        TARGET();
    }
    NEXT();
}

/* Type-specialized RHS-is-known-int32 binary TOS stencils (single tag check on LHS!) */

int64_t STENCIL_CC stencil_add_rhs_i32_tos(STENCIL_ARGS) {
    QjsJitVal lhs = sp[-1];
    if (LIKELY(qjs_val_is_i32(lhs))) {
        int32_t res;
        sp--;
        if (LIKELY(!__builtin_add_overflow(qjs_val_i32(lhs), qjs_val_i32(tos), &res))) {
            NEXT_TOS_I32(res);
        }
        NEXT_TOS_F64((double)qjs_val_i32(lhs) + (double)qjs_val_i32(tos));
    }
    if (LIKELY(qjs_val_is_f64(lhs))) {
        sp--;
        NEXT_TOS_F64(qjs_val_f64(lhs) + (double)qjs_val_i32(tos));
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    QjsJitVal res = sp[-2];
    sp -= 2;
    NEXT_TOS(res);
}

int64_t STENCIL_CC stencil_sub_rhs_i32_tos(STENCIL_ARGS) {
    QjsJitVal lhs = sp[-1];
    if (LIKELY(qjs_val_is_i32(lhs))) {
        int32_t res;
        sp--;
        if (LIKELY(!__builtin_sub_overflow(qjs_val_i32(lhs), qjs_val_i32(tos), &res))) {
            NEXT_TOS_I32(res);
        }
        NEXT_TOS_F64((double)qjs_val_i32(lhs) - (double)qjs_val_i32(tos));
    }
    if (LIKELY(qjs_val_is_f64(lhs))) {
        sp--;
        NEXT_TOS_F64(qjs_val_f64(lhs) - (double)qjs_val_i32(tos));
    }
    FLUSH_TOS();
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) {
        SF_CUR_SP(sf) = sp - 2;
        return -1;
    }
    QjsJitVal res = sp[-2];
    sp -= 2;
    NEXT_TOS(res);
}

#define DEF_BIT_RHS_I32_TOS(name, expr) \
int64_t STENCIL_CC stencil_##name##_rhs_i32_tos(STENCIL_ARGS) { \
    QjsJitVal lhs = sp[-1]; \
    if (LIKELY(qjs_val_is_i32(lhs))) { \
        int32_t a = qjs_val_i32(lhs), b = qjs_val_i32(tos); \
        sp--; \
        NEXT_TOS_I32(expr); \
    } \
    FLUSH_TOS(); \
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) { \
        SF_CUR_SP(sf) = sp - 2; \
        return -1; \
    } \
    QjsJitVal res = sp[-2]; \
    sp -= 2; \
    NEXT_TOS(res); \
}

DEF_BIT_RHS_I32_TOS(bit_and, (a & b))
DEF_BIT_RHS_I32_TOS(bit_or,  (a | b))
DEF_BIT_RHS_I32_TOS(bit_xor, (a ^ b))
DEF_BIT_RHS_I32_TOS(shl,     (int32_t)((uint32_t)a << (b & 31)))
DEF_BIT_RHS_I32_TOS(sar,     (a >> (b & 31)))

#define DEF_CMP_RHS_I32_TOS(name, op) \
int64_t STENCIL_CC stencil_##name##_rhs_i32_tos(STENCIL_ARGS) { \
    QjsJitVal lhs = sp[-1]; \
    if (LIKELY(qjs_val_is_i32(lhs))) { \
        int b = (qjs_val_i32(lhs) op qjs_val_i32(tos)); \
        sp--; \
        NEXT_TOS(qjs_mk_bool(b)); \
    } \
    if (LIKELY(qjs_val_is_f64(lhs))) { \
        int b = (qjs_val_f64(lhs) op (double)qjs_val_i32(tos)); \
        sp--; \
        NEXT_TOS(qjs_mk_bool(b)); \
    } \
    FLUSH_TOS(); \
    if (UNLIKELY(HELPER_0(BinarySlowFn)(ctx, sf, sp, uimm16_0()) < 0)) { \
        SF_CUR_SP(sf) = sp - 2; \
        return -1; \
    } \
    QjsJitVal res = sp[-2]; \
    sp -= 2; \
    NEXT_TOS(res); \
}

DEF_CMP_RHS_I32_TOS(lt,  <)
DEF_CMP_RHS_I32_TOS(lte, <=)
DEF_CMP_RHS_I32_TOS(gt,  >)
DEF_CMP_RHS_I32_TOS(gte, >=)
