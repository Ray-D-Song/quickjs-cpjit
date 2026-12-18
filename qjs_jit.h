/*
 * Copy-and-Patch JIT Runtime for QuickJS-NG (x86_64 Linux).
 * Included directly inside quickjs.c so it shares internal types & slow helpers
 * with zero symbol-export overhead and compile-time _Static_assert ABI checks.
 */
#ifndef QJS_JIT_H
#define QJS_JIT_H

#if (defined(__linux__) || defined(__APPLE__)) && (defined(__x86_64__) || defined(__aarch64__))

#include <sys/mman.h>
#include <time.h>
#if defined(__APPLE__) && defined(__aarch64__)
#include <pthread.h>
#include <libkern/OSCacheControl.h>
#endif
#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif
#include "qjs_jit_abi.h"
#if defined(__x86_64__)
#include "qjs_stencils_x86_64.h"
#elif defined(__aarch64__)
#include "qjs_stencils_aarch64.h"
#endif

/* Compile-time ABI layout verification against quickjs.c structs */
_Static_assert((int)offsetof(JSMallocBlockHeader, ref_count) - (int)offsetof(JSMallocBlockHeader, user_data) == QJS_OFF_REF_COUNT, "JSMallocBlockHeader.ref_count offset mismatch");
_Static_assert(sizeof(JSValue) == sizeof(QjsJitVal), "JSValue size mismatch");
_Static_assert(sizeof(JSProperty) == sizeof(QjsJitProp), "JSProperty size mismatch");
_Static_assert(JS_TAG_FIRST == QJS_TAG_FIRST && JS_TAG_STRING == QJS_TAG_STRING && JS_TAG_SYMBOL == QJS_TAG_SYMBOL, "JS_TAG enum mismatch");
_Static_assert(sizeof(QjsInlineCache) == sizeof(QjsJitIc), "QjsInlineCache size mismatch");
_Static_assert(sizeof(JSStackFrame) == 96, "JSStackFrame size mismatch");
_Static_assert(offsetof(JSStackFrame, prev_frame) == QJS_OFF_SF_PREV, "JSStackFrame.prev_frame offset mismatch");
_Static_assert(offsetof(JSStackFrame, cur_func) == QJS_OFF_SF_CUR_FUNC, "JSStackFrame.cur_func offset mismatch");
_Static_assert(offsetof(JSStackFrame, arg_buf) == QJS_OFF_SF_ARG_BUF, "JSStackFrame.arg_buf offset mismatch");
_Static_assert(offsetof(JSStackFrame, var_buf) == QJS_OFF_SF_VAR_BUF, "JSStackFrame.var_buf offset mismatch");
_Static_assert(offsetof(JSStackFrame, var_refs) == QJS_OFF_SF_VAR_REFS, "JSStackFrame.var_refs offset mismatch");
_Static_assert(offsetof(JSStackFrame, cur_pc) == QJS_OFF_SF_CUR_PC, "JSStackFrame.cur_pc offset mismatch");
_Static_assert(offsetof(JSStackFrame, var_ref_count) == QJS_OFF_SF_VAR_REF_CNT, "JSStackFrame.var_ref_count offset mismatch");
_Static_assert(offsetof(JSStackFrame, arg_count) == QJS_OFF_SF_ARG_CNT, "JSStackFrame.arg_count offset mismatch");
_Static_assert(offsetof(JSStackFrame, is_strict_mode) == QJS_OFF_SF_STRICT, "JSStackFrame.is_strict_mode offset mismatch");
_Static_assert(offsetof(JSStackFrame, cur_sp) == QJS_OFF_SF_CUR_SP, "JSStackFrame.cur_sp offset mismatch");
_Static_assert(offsetof(JSStackFrame, cur_gc_obj) == QJS_OFF_SF_CUR_GC_OBJ, "JSStackFrame.cur_gc_obj offset mismatch");
_Static_assert(offsetof(JSStackFrame, jit_ret) == QJS_OFF_SF_JIT_RET, "JSStackFrame.jit_ret offset mismatch");
_Static_assert(offsetof(JSStackFrame, jit_this) == QJS_OFF_SF_JIT_THIS, "JSStackFrame.jit_this offset mismatch");
_Static_assert(offsetof(JSStackFrame, jit_var_refs) == QJS_OFF_SF_JIT_VREFS, "JSStackFrame.jit_var_refs offset mismatch");
_Static_assert(offsetof(JSVarRef, pvalue) == QJS_OFF_VR_PVALUE, "JSVarRef.pvalue offset mismatch");
_Static_assert(offsetof(JSObject, class_id) == QJS_OFF_OBJ_CLASS_ID, "JSObject.class_id offset mismatch");
_Static_assert(offsetof(JSObject, shape) == QJS_OFF_OBJ_SHAPE, "JSObject.shape offset mismatch");
_Static_assert(offsetof(JSObject, prop) == QJS_OFF_OBJ_PROP, "JSObject.prop offset mismatch");
_Static_assert(offsetof(JSObject, u.func.function_bytecode) == QJS_OFF_OBJ_FUNC_BC, "JSObject.u.func.function_bytecode offset mismatch");
_Static_assert(offsetof(JSFunctionBytecode, arg_count) == QJS_OFF_BC_ARG_COUNT, "JSFunctionBytecode.arg_count offset mismatch");
_Static_assert(offsetof(JSFunctionBytecode, var_count) == QJS_OFF_BC_VAR_COUNT, "JSFunctionBytecode.var_count offset mismatch");
_Static_assert(offsetof(JSFunctionBytecode, realm) == QJS_OFF_BC_REALM, "JSFunctionBytecode.realm offset mismatch");
_Static_assert(offsetof(JSFunctionBytecode, cpool) == QJS_OFF_BC_CPOOL, "JSFunctionBytecode.cpool offset mismatch");
_Static_assert(offsetof(JSFunctionBytecode, jit_entry) == QJS_OFF_BC_JIT_ENTRY, "JSFunctionBytecode.jit_entry offset mismatch");
_Static_assert(offsetof(JSFunctionBytecode, jit_flags) == QJS_OFF_BC_JIT_FLAGS, "JSFunctionBytecode.jit_flags offset mismatch");
_Static_assert(JS_CLASS_BYTECODE_FUNCTION == QJS_CLASS_BYTECODE_FUNCTION, "JS_CLASS_BYTECODE_FUNCTION mismatch");
_Static_assert(offsetof(JSObject, u.array.u.ptr) == QJS_OFF_OBJ_ARRAY_PTR, "JSObject.u.array.u.ptr offset mismatch");
_Static_assert(offsetof(JSObject, u.array.count) == QJS_OFF_OBJ_ARRAY_COUNT, "JSObject.u.array.count offset mismatch");
_Static_assert(offsetof(JSShape, shape_id) == QJS_OFF_SHAPE_ID, "JSShape.shape_id offset mismatch");
_Static_assert(JS_CLASS_ARRAY == QJS_CLASS_ARRAY, "JS_CLASS_ARRAY mismatch");
_Static_assert(JS_CLASS_UINT8_ARRAY == QJS_CLASS_UINT8_ARRAY, "JS_CLASS_UINT8_ARRAY mismatch");
_Static_assert(JS_CLASS_INT32_ARRAY == QJS_CLASS_INT32_ARRAY, "JS_CLASS_INT32_ARRAY mismatch");
_Static_assert(JS_CLASS_FLOAT32_ARRAY == QJS_CLASS_FLOAT32_ARRAY, "JS_CLASS_FLOAT32_ARRAY mismatch");
_Static_assert(JS_CLASS_FLOAT64_ARRAY == QJS_CLASS_FLOAT64_ARRAY, "JS_CLASS_FLOAT64_ARRAY mismatch");

#define QJS_JIT_SLAB_SIZE       (256u * 1024u)
#define QJS_JIT_MAX_CODE_BYTES  (16u * 1024u * 1024u)
#define QJS_JIT_CALL_THRESHOLD  16

typedef struct QjsJitSlab {
    struct QjsJitSlab *next;
    uint8_t *mem;
    size_t size;
    size_t used;
    size_t code_bytes;
    uint32_t live_funcs;
    bool is_exec;
    bool is_trampoline;
} QjsJitSlab;

typedef int64_t (*QjsJitTrampolineFn)(void *entry, JSContext *ctx, JSStackFrame *sf,
                                      JSValue *sp, JSValue *vars, JSValue *args, JSValue *cpool,
                                      JSValue rloc0, JSValue rloc1);

static uint64_t qjs_jit_now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

static QjsJitSlab *qjs_jit_alloc_slab(JSRuntime *rt, size_t min_size)
{
    size_t sz = QJS_JIT_SLAB_SIZE;
    if (min_size > sz)
        sz = (min_size + 4095u) & ~4095u;
    if (rt->jit_code_bytes + sz > QJS_JIT_MAX_CODE_BYTES)
        return NULL;
#if defined(__APPLE__) && defined(__aarch64__)
    void *mem = mmap(NULL, sz, PROT_READ | PROT_WRITE | PROT_EXEC,
                     MAP_PRIVATE | MAP_ANON | MAP_JIT, -1, 0);
#else
    void *mem = mmap(NULL, sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
#endif
    if (mem == MAP_FAILED)
        return NULL;
    QjsJitSlab *slab = js_mallocz_rt(rt, sizeof(*slab));
    if (!slab) {
        munmap(mem, sz);
        return NULL;
    }
    slab->mem = (uint8_t *)mem;
    slab->size = sz;
    slab->used = 0;
#if defined(__APPLE__) && defined(__aarch64__)
    slab->is_exec = true;
#else
    slab->is_exec = false;
#endif
    slab->next = rt->jit_slabs;
    rt->jit_slabs = slab;
    return slab;
}

static inline bool qjs_jit_make_writable(QjsJitSlab *slab)
{
#if defined(__APPLE__) && defined(__aarch64__)
    (void)slab;
    pthread_jit_write_protect_np(0);
    return true;
#else
    if (slab->is_exec) {
        if (mprotect(slab->mem, slab->size, PROT_READ | PROT_WRITE) != 0)
            return false;
        slab->is_exec = false;
    }
    return true;
#endif
}

static inline bool qjs_jit_make_executable(QjsJitSlab *slab, void *addr, size_t len)
{
#if defined(__APPLE__) && defined(__aarch64__)
    (void)slab;
    pthread_jit_write_protect_np(1);
    sys_icache_invalidate(addr, len);
    return true;
#else
#if defined(__aarch64__)
    __builtin___clear_cache((char *)addr, (char *)addr + len);
#else
    (void)addr; (void)len;
#endif
    if (mprotect(slab->mem, slab->size, PROT_READ | PROT_EXEC) != 0)
        return false;
    slab->is_exec = true;
    return true;
#endif
}

static void qjs_jit_free_slabs(JSRuntime *rt)
{
    QjsJitSlab *s = rt->jit_slabs;
    while (s) {
        QjsJitSlab *next = s->next;
        if (s->mem)
            munmap(s->mem, s->size);
        js_free_rt(rt, s);
        s = next;
    }
    rt->jit_slabs = NULL;
    rt->jit_trampoline = NULL;
}

static void qjs_jit_release_func(JSRuntime *rt, void *entry)
{
    uint8_t *p = (uint8_t *)entry;
    QjsJitSlab **pp = &rt->jit_slabs;
    while (*pp) {
        QjsJitSlab *s = *pp;
        if (p >= s->mem && p < s->mem + s->size) {
            if (s->live_funcs > 0)
                s->live_funcs--;
            if (s->live_funcs == 0 && !s->is_trampoline) {
                *pp = s->next;
                if (rt->jit_code_bytes >= s->code_bytes)
                    rt->jit_code_bytes -= s->code_bytes;
                else
                    rt->jit_code_bytes = 0;
                munmap(s->mem, s->size);
                js_free_rt(rt, s);
            }
            return;
        }
        pp = &s->next;
    }
}

static bool qjs_jit_ensure_trampoline(JSRuntime *rt)
{
    if (likely(rt->jit_trampoline != NULL))
        return true;
    QjsJitSlab *slab = qjs_jit_alloc_slab(rt, 4096);
    if (!slab)
        return false;
    slab->is_trampoline = true;
    if (!qjs_jit_make_writable(slab))
        return false;
    memcpy(slab->mem, desc_qjs_jit_trampoline.code, desc_qjs_jit_trampoline.size);
    slab->used = (desc_qjs_jit_trampoline.size + 15u) & ~15u;
    if (!qjs_jit_make_executable(slab, slab->mem, desc_qjs_jit_trampoline.size))
        return false;
    rt->jit_trampoline = (void *)slab->mem;
    return true;
}

/* ==================== Runtime C Helpers called by Stencils ==================== */

static void qjs_jit_h_free_value(JSContext *ctx, JSValue v)
{
    js_free_value_rt(ctx->rt, v);
}

static inline JSFunctionBytecode *qjs_jit_sf_b(JSStackFrame *sf)
{
    return JS_VALUE_GET_OBJ(sf->cur_func)->u.func.function_bytecode;
}

static int qjs_jit_h_add_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_add_slow(ctx, sp);
}

static int qjs_jit_h_sub_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_binary_arith_slow(ctx, sp, OP_sub);
}

static int qjs_jit_h_mul_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_binary_arith_slow(ctx, sp, OP_mul);
}

static int qjs_jit_h_div_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_binary_arith_slow(ctx, sp, OP_div);
}

static int qjs_jit_h_mod_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_binary_arith_slow(ctx, sp, OP_mod);
}

static int qjs_jit_h_shl_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_binary_logic_slow(ctx, sp, OP_shl);
}

static int qjs_jit_h_sar_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_binary_logic_slow(ctx, sp, OP_sar);
}

static int qjs_jit_h_shr_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_binary_logic_slow(ctx, sp, OP_shr);
}

static int qjs_jit_h_and_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_binary_logic_slow(ctx, sp, OP_and);
}

static int qjs_jit_h_or_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_binary_logic_slow(ctx, sp, OP_or);
}

static int qjs_jit_h_xor_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_binary_logic_slow(ctx, sp, OP_xor);
}

static int qjs_jit_h_lt_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_relational_slow(ctx, sp, OP_lt);
}

static int qjs_jit_h_lte_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_relational_slow(ctx, sp, OP_lte);
}

static int qjs_jit_h_gt_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_relational_slow(ctx, sp, OP_gt);
}

static int qjs_jit_h_gte_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_relational_slow(ctx, sp, OP_gte);
}

static int qjs_jit_h_strict_eq_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_strict_eq_slow(ctx, sp, 0);
}

static int qjs_jit_h_strict_neq_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_strict_eq_slow(ctx, sp, 1);
}

static int qjs_jit_h_eq_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_eq_slow(ctx, sp, 0);
}

static int qjs_jit_h_neq_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_eq_slow(ctx, sp, 1);
}

static int qjs_jit_h_get_var(JSContext *ctx, JSStackFrame *sf, JSValue *sp,
                             uint32_t atom, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    JSValue val = JS_GetGlobalVar(ctx, (JSAtom)atom, false);
    if (unlikely(JS_IsException(val)))
        return -1;
    sp[0] = val;
    return 0;
}

static int qjs_jit_h_put_var(JSContext *ctx, JSStackFrame *sf, JSValue *sp,
                             uint32_t atom, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    int ret = JS_SetGlobalVar(ctx, (JSAtom)atom, sp[-1], 0);
    return (ret < 0) ? -1 : 0;
}

static int qjs_jit_h_object(JSContext *ctx, JSValue *sp)
{
    JSValue v = JS_NewObject(ctx);
    if (unlikely(JS_IsException(v)))
        return -1;
    sp[0] = v;
    return 0;
}

static int qjs_jit_h_to_propkey_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    JSValue v = JS_ToPropertyKey(ctx, sp[-1]);
    if (unlikely(JS_IsException(v)))
        return -1;
    JS_FreeValue(ctx, sp[-1]);
    sp[-1] = v;
    return 0;
}

static int qjs_jit_h_to_propkey2_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    if (unlikely(JS_IsUndefined(sp[-2]) || JS_IsNull(sp[-2]))) {
        JS_ThrowTypeError(ctx, "value has no property");
        return -1;
    }
    JSValue v = JS_ToPropertyKey(ctx, sp[-1]);
    if (unlikely(JS_IsException(v)))
        return -1;
    JS_FreeValue(ctx, sp[-1]);
    sp[-1] = v;
    return 0;
}

static int qjs_jit_h_instanceof(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    return js_operator_instanceof(ctx, sp);
}

static int qjs_jit_h_typeof(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    (void)sf; (void)pc_off;
    JSValue op1 = sp[-1];
    JSAtom atom = js_operator_typeof(ctx, op1);
    JS_FreeValue(ctx, op1);
    sp[-1] = JS_AtomToString(ctx, atom);
    return 0;
}

static inline int qjs_jit_fast_call(JSContext *ctx, JSStackFrame *caller_sf,
                                    JSValue func_obj, JSValue this_obj,
                                    uint32_t argc, JSValue *call_argv,
                                    JSValue *ret_out);

static int qjs_jit_h_call_constructor(JSContext *ctx, JSStackFrame *sf, JSValue *sp,
                                      uint32_t argc, uint32_t pc_off)
{
    JSValue *call_argv = sp - argc;
    JSRuntime *rt = ctx->rt;
    JSValue func_obj = call_argv[-2];
    JSValue new_target = call_argv[-1];
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;

    /* Fast path: normal `new Foo(args...)` on compiled JS constructor with cached prop capacity */
    if (likely(func_obj == new_target && JS_VALUE_GET_TAG(func_obj) == JS_TAG_OBJECT)) {
        JSObject *fp = JS_VALUE_GET_OBJ(func_obj);
        if (likely(fp->class_id == JS_CLASS_BYTECODE_FUNCTION && fp->is_constructor)) {
            JSFunctionBytecode *b = fp->u.func.function_bytecode;
            if (likely((b->jit_flags & QJS_JIT_FLAG_FAST_CALL) &&
                       b->realm == ctx && (int)argc >= b->arg_count &&
                       !b->is_derived_class_constructor && !b->need_home_object)) {
                JSProperty *pr;
                JSShapeProperty *prs = find_own_property(&pr, fp, JS_ATOM_prototype);
                if (likely(prs && (prs->flags & JS_PROP_TMASK) == JS_PROP_NORMAL &&
                           JS_VALUE_GET_TAG(pr->u.value) == JS_TAG_OBJECT)) {
                    JSValue this_obj = JS_NewObjectProtoClass(ctx, pr->u.value, JS_CLASS_OBJECT);
                    if (unlikely(JS_IsException(this_obj))) {
                        for (int i = -2; i < (int)argc; i++) {
                            if (JS_VALUE_HAS_REF_COUNT(call_argv[i]))
                                JS_FreeValueRT(rt, call_argv[i]);
                        }
                        return -1;
                    }
                    JSValue ret_val = JS_UNDEFINED;
                    int fc = qjs_jit_fast_call(ctx, sf, func_obj, this_obj, argc, call_argv, &ret_val);
                    if (likely(fc <= 0)) {
                        for (int i = -2; i < (int)argc; i++) {
                            if (JS_VALUE_HAS_REF_COUNT(call_argv[i]))
                                JS_FreeValueRT(rt, call_argv[i]);
                        }
                        if (unlikely(fc < 0)) {
                            JS_FreeValueRT(rt, this_obj);
                            return -1;
                        }
                        if (unlikely(JS_VALUE_GET_TAG(ret_val) == JS_TAG_OBJECT)) {
                            JS_FreeValueRT(rt, this_obj);
                            call_argv[-2] = ret_val;
                        } else {
                            if (JS_VALUE_HAS_REF_COUNT(ret_val))
                                JS_FreeValueRT(rt, ret_val);
                            call_argv[-2] = this_obj;
                        }
                        return 0;
                    }
                    JS_FreeValueRT(rt, this_obj);
                }
            }
        }
    }

    JSValue ret_val = JS_CallConstructorInternal(ctx, func_obj, new_target,
                                                 (int)argc, vc(call_argv), 0);
    for (int i = -2; i < (int)argc; i++) {
        if (JS_VALUE_HAS_REF_COUNT(call_argv[i]))
            JS_FreeValueRT(rt, call_argv[i]);
    }
    if (unlikely(JS_IsException(ret_val)))
        return -1;
    call_argv[-2] = ret_val;
    return 0;
}

static int qjs_jit_h_to_bool_slow(JSContext *ctx, JSValue v)
{
    int b = JS_ToBool(ctx, v);
    JS_FreeValue(ctx, v);
    return b;
}

static int qjs_jit_h_get_field_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp,
                                    QjsInlineCache *ic)
{
    JSRuntime *rt = ctx->rt;
    JSAtom atom = (JSAtom)ic->atom;
    uint32_t pc_off = ic->next_pc_off;
    JSValue obj = sp[-1], val;
    if (unlikely(rt->cpjit_metrics)) rt->jit_ic_misses++;
    if (likely(JS_VALUE_GET_TAG(obj) == JS_TAG_OBJECT)) {
        JSObject *orig_p = JS_VALUE_GET_OBJ(obj);
        JSObject *p = orig_p;
        JSProperty *pr;
        JSShapeProperty *prs;
        for (;;) {
            prs = find_own_property(&pr, p, atom);
            if (prs) {
                if (unlikely(prs->flags & JS_PROP_TMASK))
                    goto slow;
                val = js_dup(pr->u.value);
                if (p == orig_p) {
                    qjs_ic_record(ic, orig_p->shape->shape_id, 0, NULL,
                                  (uint32_t)(pr - p->prop));
                } else {
                    qjs_ic_record(ic, orig_p->shape->shape_id, rt->proto_epoch,
                                  p, (uint32_t)(pr - p->prop));
                }
                JS_FreeValue(ctx, obj);
                sp[-1] = val;
                return 0;
            }
            if (unlikely(p->is_exotic)) {
                obj = JS_MKPTR(JS_TAG_OBJECT, p);
                goto slow;
            }
            p = p->shape->proto;
            if (!p) {
                JS_FreeValue(ctx, sp[-1]);
                sp[-1] = JS_UNDEFINED;
                return 0;
            }
        }
    }
 slow:
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    val = JS_GetPropertyInternal(ctx, obj, atom, sp[-1], false);
    JS_FreeValue(ctx, sp[-1]);
    if (unlikely(JS_IsException(val)))
        return -1;
    sp[-1] = val;
    return 0;
}

static int qjs_jit_h_get_field2_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp,
                                     QjsInlineCache *ic)
{
    JSRuntime *rt = ctx->rt;
    JSAtom atom = (JSAtom)ic->atom;
    uint32_t pc_off = ic->next_pc_off;
    JSValue obj = sp[-1], val;
    if (unlikely(rt->cpjit_metrics)) rt->jit_ic_misses++;
    if (likely(JS_VALUE_GET_TAG(obj) == JS_TAG_OBJECT)) {
        JSObject *orig_p = JS_VALUE_GET_OBJ(obj);
        JSObject *p = orig_p;
        JSProperty *pr;
        JSShapeProperty *prs;
        for (;;) {
            prs = find_own_property(&pr, p, atom);
            if (prs) {
                if (unlikely(prs->flags & JS_PROP_TMASK))
                    goto slow;
                val = js_dup(pr->u.value);
                if (p == orig_p) {
                    qjs_ic_record(ic, orig_p->shape->shape_id, 0, NULL,
                                  (uint32_t)(pr - p->prop));
                } else {
                    qjs_ic_record(ic, orig_p->shape->shape_id, rt->proto_epoch,
                                  p, (uint32_t)(pr - p->prop));
                }
                sp[0] = val;
                return 0;
            }
            if (unlikely(p->is_exotic)) {
                obj = JS_MKPTR(JS_TAG_OBJECT, p);
                goto slow;
            }
            p = p->shape->proto;
            if (!p) {
                sp[0] = JS_UNDEFINED;
                return 0;
            }
        }
    }
 slow:
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    val = JS_GetPropertyInternal(ctx, obj, atom, sp[-1], false);
    if (unlikely(JS_IsException(val)))
        return -1;
    sp[0] = val;
    return 0;
}

static int qjs_jit_h_put_field_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp,
                                    QjsInlineCache *ic)
{
    JSRuntime *rt = ctx->rt;
    JSAtom atom = (JSAtom)ic->atom;
    uint32_t pc_off = ic->next_pc_off;
    JSValue obj = sp[-2];
    if (unlikely(rt->cpjit_metrics)) rt->jit_ic_misses++;
    if (likely(JS_VALUE_GET_TAG(obj) == JS_TAG_OBJECT)) {
        JSObject *p = JS_VALUE_GET_OBJ(obj);
        JSProperty *pr;
        JSShapeProperty *prs = find_own_property(&pr, p, atom);
        if (prs && likely((prs->flags & (JS_PROP_TMASK | JS_PROP_WRITABLE | JS_PROP_LENGTH)) == JS_PROP_WRITABLE)) {
            qjs_ic_record(ic, p->shape->shape_id, 0, NULL, (uint32_t)(pr - p->prop));
            set_value(ctx, &pr->u.value, sp[-1]);
            JS_FreeValue(ctx, obj);
            return 0;
        }
    }
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    int ret = JS_SetPropertyInternal2(ctx, obj, atom, sp[-1], obj, JS_PROP_THROW_STRICT);
    JS_FreeValue(ctx, obj);
    return (ret < 0) ? -1 : 0;
}

static int qjs_jit_h_get_array_el_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    JSValue val = JS_GetPropertyValue(ctx, sp[-2], sp[-1]);
    JS_FreeValue(ctx, sp[-2]);
    if (unlikely(JS_IsException(val)))
        return -1;
    sp[-2] = val;
    return 0;
}

static int qjs_jit_h_put_array_el_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    int ret = JS_SetPropertyValue(ctx, sp[-3], sp[-2], sp[-1], JS_PROP_THROW_STRICT);
    JS_FreeValue(ctx, sp[-3]);
    return (ret < 0) ? -1 : 0;
}

static int qjs_jit_h_get_length_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    JSValue val = JS_GetProperty(ctx, sp[-1], JS_ATOM_length);
    JS_FreeValue(ctx, sp[-1]);
    if (unlikely(JS_IsException(val)))
        return -1;
    sp[-1] = val;
    return 0;
}

static int qjs_jit_h_inc_loc_slow(JSContext *ctx, JSStackFrame *sf, JSValue *vars,
                                  uint32_t idx, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    JSValue op1 = js_dup(vars[idx]);
    if (js_unary_arith_slow(ctx, &op1 + 1, OP_inc))
        return -1;
    set_value(ctx, &vars[idx], op1);
    return 0;
}

static int qjs_jit_h_dec_loc_slow(JSContext *ctx, JSStackFrame *sf, JSValue *vars,
                                  uint32_t idx, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    JSValue op1 = js_dup(vars[idx]);
    if (js_unary_arith_slow(ctx, &op1 + 1, OP_dec))
        return -1;
    set_value(ctx, &vars[idx], op1);
    return 0;
}

static int qjs_jit_h_add_loc_slow(JSContext *ctx, JSStackFrame *sf, JSValue *sp,
                                  uint32_t idx, uint32_t pc_off)
{
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    JSValue tmp[2] = { js_dup(sf->var_buf[idx]), sp[-1] };
    if (js_add_slow(ctx, tmp + 2))
        return -1;
    set_value(ctx, &sf->var_buf[idx], tmp[0]);
    return 0;
}

/* Medium-frame helper (9..32 slots) kept out-of-line so small leaf calls only use local_buf[8] */
static no_inline int qjs_jit_fast_call_med(JSContext *ctx, JSStackFrame *caller_sf,
                                           JSValue func_obj, JSValue this_obj,
                                           uint32_t argc, JSValue *call_argv,
                                           JSObject *p, JSFunctionBytecode *b,
                                           JSValue *ret_out)
{
    JSRuntime *rt = ctx->rt;
    JSStackFrame child_sf;
    JSValue local_buf[32];
    if (unlikely(js_check_stack_overflow(rt, 0))) {
        JS_ThrowStackOverflow(ctx);
        if (needs_backtrace(rt->current_exception) || JS_IsUndefined(ctx->error_back_trace))
            build_backtrace(ctx, rt->current_exception, JS_UNDEFINED, NULL, 0, 0, 0);
        return -1;
    }
    child_sf.prev_frame = caller_sf;
    child_sf.cur_func = func_obj;
    child_sf.arg_buf = call_argv;
    child_sf.var_buf = local_buf;
    child_sf.arg_count = (int)argc;
    child_sf.var_ref_count = 0;
    child_sf.is_strict_mode = b->is_strict_mode;
    child_sf.is_constructor = 0;
    child_sf.cur_gc_obj = NULL;
    child_sf.cur_pc = NULL;
    child_sf.jit_this = this_obj;
    child_sf.jit_var_refs = p->u.func.var_refs;

    int vc = b->var_count;
    for (int i = 0; i < vc; i++)
        local_buf[i] = JS_UNDEFINED;

    rt->current_stack_frame = &child_sf;
    if (unlikely(rt->cpjit_metrics)) rt->jit_entries++;
    int64_t jit_res = qjs_jit_enter(rt, b->jit_entry, b->realm, &child_sf,
                                    local_buf + vc, local_buf, call_argv, b->cpool);
    if (unlikely(jit_res < 0)) {
        if (needs_backtrace(rt->current_exception) || JS_IsUndefined(ctx->error_back_trace))
            build_backtrace(ctx, rt->current_exception, JS_UNDEFINED, NULL, 0, 0, 0);
    }
    rt->current_stack_frame = caller_sf;

    JSValue *end_sp = child_sf.cur_sp;
    for (JSValue *pv = local_buf; pv < end_sp; pv++) {
        if (JS_VALUE_HAS_REF_COUNT(*pv))
            JS_FreeValueRT(rt, *pv);
    }
    if (likely(jit_res == 0)) {
        *ret_out = child_sf.jit_ret;
        return 0;
    }
    return -1;
}

/* Lightweight JIT-to-JIT fast call: bypasses JS_CallInternal for hot compiled JS functions */
static inline int qjs_jit_fast_call(JSContext *ctx, JSStackFrame *caller_sf,
                                    JSValue func_obj, JSValue this_obj,
                                    uint32_t argc, JSValue *call_argv,
                                    JSValue *ret_out)
{
    if (unlikely(JS_VALUE_GET_TAG(func_obj) != JS_TAG_OBJECT))
        return 1;
    JSObject *p = JS_VALUE_GET_OBJ(func_obj);
    if (unlikely(p->class_id != JS_CLASS_BYTECODE_FUNCTION))
        return 1;
    JSFunctionBytecode *b = p->u.func.function_bytecode;
    if (unlikely(!(b->jit_flags & QJS_JIT_FLAG_FAST_CALL)))
        return 1;
    if (unlikely((int)argc < b->arg_count))
        return 1;
    if (unlikely((b->jit_flags & QJS_JIT_FLAG_NEEDS_OBJ_THIS) &&
                 JS_VALUE_GET_TAG(this_obj) != JS_TAG_OBJECT))
        return 1;
    JSRuntime *rt = ctx->rt;
    if (unlikely(rt->interrupt_handler != NULL))
        return 1;

    if (unlikely(b->var_count + b->stack_size > 8))
        return qjs_jit_fast_call_med(ctx, caller_sf, func_obj, this_obj, argc, call_argv, p, b, ret_out);

    JSStackFrame child_sf;
    JSValue local_buf[8];
    if (unlikely(js_check_stack_overflow(rt, 0))) {
        JS_ThrowStackOverflow(ctx);
        if (needs_backtrace(rt->current_exception) || JS_IsUndefined(ctx->error_back_trace)) {
            build_backtrace(ctx, rt->current_exception, JS_UNDEFINED, NULL, 0, 0, 0);
        }
        return -1;
    }

    child_sf.prev_frame = caller_sf;
    child_sf.cur_func = func_obj;
    child_sf.arg_buf = call_argv;
    child_sf.var_buf = local_buf;
    child_sf.arg_count = (int)argc;
    child_sf.var_ref_count = 0;
    child_sf.is_strict_mode = b->is_strict_mode;
    child_sf.is_constructor = 0;
    child_sf.cur_gc_obj = NULL;
    child_sf.cur_pc = NULL;
    child_sf.jit_this = this_obj;
    child_sf.jit_var_refs = p->u.func.var_refs;

    int vc = b->var_count;
    for (int i = 0; i < vc; i++)
        local_buf[i] = JS_UNDEFINED;

    rt->current_stack_frame = &child_sf;
    if (unlikely(rt->cpjit_metrics)) rt->jit_entries++;
    int64_t jit_res = qjs_jit_enter(rt, b->jit_entry, b->realm, &child_sf,
                                    local_buf + vc, local_buf, call_argv, b->cpool);
    if (unlikely(jit_res < 0)) {
        if (needs_backtrace(rt->current_exception) || JS_IsUndefined(ctx->error_back_trace)) {
            build_backtrace(ctx, rt->current_exception, JS_UNDEFINED, NULL, 0, 0, 0);
        }
    }
    rt->current_stack_frame = caller_sf;

    JSValue *end_sp = child_sf.cur_sp;
    for (JSValue *pv = local_buf; pv < end_sp; pv++) {
        if (JS_VALUE_HAS_REF_COUNT(*pv))
            JS_FreeValueRT(rt, *pv);
    }

    if (likely(jit_res == 0)) {
        *ret_out = child_sf.jit_ret;
        return 0;
    }
    return -1;
}

static int qjs_jit_h_call(JSContext *ctx, JSStackFrame *sf, JSValue *sp,
                          uint32_t argc, uint32_t pc_off)
{
    JSValue *call_argv = sp - argc;
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    JSValue ret_val;
    int fc = qjs_jit_fast_call(ctx, sf, call_argv[-1], JS_UNDEFINED, argc, call_argv, &ret_val);
    bool is_exc = false;
    if (unlikely(fc != 0)) {
        if (fc < 0) {
            is_exc = true;
        } else {
            ret_val = JS_CallInternal(ctx, call_argv[-1], JS_UNDEFINED,
                                      JS_UNDEFINED, (int)argc, vc(call_argv), 0);
            if (unlikely(JS_IsException(ret_val)))
                is_exc = true;
        }
    }
    JSRuntime *rt = ctx->rt;
    for (int i = -1; i < (int)argc; i++) {
        if (JS_VALUE_HAS_REF_COUNT(call_argv[i]))
            JS_FreeValueRT(rt, call_argv[i]);
    }
    if (unlikely(is_exc))
        return -1;
    call_argv[-1] = ret_val;
    return 0;
}

static int qjs_jit_h_call_method(JSContext *ctx, JSStackFrame *sf, JSValue *sp,
                                 uint32_t argc, uint32_t pc_off)
{
    JSValue *call_argv = sp - argc;
    sf->cur_pc = qjs_jit_sf_b(sf)->byte_code_buf + pc_off;
    JSValue ret_val;
    int fc = qjs_jit_fast_call(ctx, sf, call_argv[-1], call_argv[-2], argc, call_argv, &ret_val);
    bool is_exc = false;
    if (unlikely(fc != 0)) {
        if (fc < 0) {
            is_exc = true;
        } else {
            ret_val = JS_CallInternal(ctx, call_argv[-1], call_argv[-2],
                                      JS_UNDEFINED, (int)argc, vc(call_argv), 0);
            if (unlikely(JS_IsException(ret_val)))
                is_exc = true;
        }
    }
    JSRuntime *rt = ctx->rt;
    for (int i = -2; i < (int)argc; i++) {
        if (JS_VALUE_HAS_REF_COUNT(call_argv[i]))
            JS_FreeValueRT(rt, call_argv[i]);
    }
    if (unlikely(is_exc))
        return -1;
    call_argv[-2] = ret_val;
    return 0;
}

static int qjs_jit_h_throw_uninit(JSContext *ctx, JSStackFrame *sf, uint32_t pc_off)
{
    JSFunctionBytecode *b = qjs_jit_sf_b(sf);
    int idx = get_u16(b->byte_code_buf + pc_off + 1);
    sf->cur_pc = b->byte_code_buf + pc_off + 3;
    JS_ThrowReferenceErrorUninitialized2(ctx, b, idx, false);
    return -1;
}

static int qjs_jit_h_array_from(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t count)
{
    (void)sf;
    JSValue *argv = sp - count;
    JSValue ret = JS_NewArrayFrom(ctx, (int)count, argv);
    if (unlikely(JS_IsException(ret)))
        return -1;
    argv[0] = ret;
    return 0;
}

static int qjs_jit_h_define_field(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t atom)
{
    (void)sf;
    JSValue obj = sp[-2];
    if (likely(JS_VALUE_GET_TAG(obj) == JS_TAG_OBJECT)) {
        JSObject *p = JS_VALUE_GET_OBJ(obj);
        if (likely(!p->is_exotic && p->extensible)) {
            JSProperty *pr;
            JSShapeProperty *prs = find_own_property(&pr, p, (JSAtom)atom);
            if (likely(!prs)) {
                pr = add_property(ctx, p, (JSAtom)atom, JS_PROP_C_W_E);
                if (unlikely(!pr)) {
                    JS_FreeValue(ctx, sp[-1]);
                    return -1;
                }
                pr->u.value = sp[-1];
                return 0;
            }
        }
    }
    int ret = JS_DefinePropertyValue(ctx, obj, (JSAtom)atom, sp[-1],
                                     JS_PROP_C_W_E | JS_PROP_THROW);
    return (ret < 0) ? -1 : 0;
}

static int qjs_jit_h_push_atom_value(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t atom)
{
    (void)sf;
    JSValue v = JS_AtomToValue(ctx, (JSAtom)atom);
    if (unlikely(JS_IsException(v)))
        return -1;
    sp[0] = v;
    return 0;
}

static int qjs_jit_h_push_empty_string(JSContext *ctx, JSValue *sp)
{
    sp[0] = js_empty_string(ctx->rt);
    return 0;
}

static int qjs_jit_h_fclosure(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t cpool_idx)
{
    JSFunctionBytecode *b = qjs_jit_sf_b(sf);
    JSValue v = js_closure(ctx, js_dup(b->cpool[cpool_idx]), sf->jit_var_refs, sf);
    if (unlikely(JS_IsException(v)))
        return -1;
    sp[0] = v;
    return 0;
}

static int qjs_jit_h_regexp(JSContext *ctx, JSValue *sp)
{
    JSValue v = js_regexp_constructor_internal(ctx, JS_UNDEFINED, sp[-2], sp[-1]);
    if (unlikely(JS_IsException(v)))
        return -1;
    sp[-2] = v;
    return 0;
}

static int qjs_jit_h_special_object(JSContext *ctx, JSStackFrame *sf, JSValue *sp, uint32_t arg)
{
    JSValue v;
    switch (arg) {
    case OP_SPECIAL_OBJECT_ARGUMENTS:
        v = js_build_arguments(ctx, sf->arg_count, vc(sf->arg_buf));
        break;
    case OP_SPECIAL_OBJECT_THIS_FUNC:
        v = js_dup(sf->cur_func);
        break;
    case OP_SPECIAL_OBJECT_HOME_OBJECT: {
        JSObject *p = JS_VALUE_GET_OBJ(sf->cur_func);
        JSObject *p1 = p->u.func.home_object;
        v = p1 ? js_dup(JS_MKPTR(JS_TAG_OBJECT, p1)) : JS_UNDEFINED;
        break;
    }
    case OP_SPECIAL_OBJECT_VAR_OBJECT:
        v = JS_NewObjectProto(ctx, JS_NULL);
        break;
    default:
        return -1;
    }
    if (unlikely(JS_IsException(v)))
        return -1;
    sp[0] = v;
    return 0;
}

static int qjs_jit_h_poll_interrupt(JSContext *ctx)
{
    return js_poll_interrupts(ctx) ? -1 : 0;
}

/* ==================== Bytecode -> Copy-and-Patch Compiler ==================== */

typedef struct QjsInsnPlan {
    const QjsStencilDesc *desc;
    uint32_t pc_off;
    uint32_t next_pc_off;
    uint32_t native_off;
    uint32_t emit_len;
    int32_t target_pc;   /* -1 if no branch */
    int32_t imm32_0;
    int32_t imm32_1;
    uint64_t imm64_0;
    uint64_t imm64_1;
    void *helper_0;
    void *helper_1;
} QjsInsnPlan;

static void qjs_jit_select_stencil(JSRuntime *rt, JSFunctionBytecode *b,
                                   uint32_t pos, uint32_t sz, QjsInsnPlan *p)
{
    const uint8_t *buf = b->byte_code_buf;
    uint8_t op = buf[pos];
    memset(p, 0, sizeof(*p));
    p->pc_off = pos;
    p->next_pc_off = pos + sz;
    p->target_pc = -1;

    switch (op) {
    case OP_return:
        p->desc = &desc_stencil_return;
        return;
    case OP_return_undef:
        p->desc = &desc_stencil_return_undef;
        return;
    case OP_push_minus1:
        p->desc = &desc_stencil_push_i32; p->imm32_0 = -1; return;
    case OP_push_0: case OP_push_1: case OP_push_2: case OP_push_3:
    case OP_push_4: case OP_push_5: case OP_push_6: case OP_push_7:
        p->desc = &desc_stencil_push_i32; p->imm32_0 = (int32_t)(op - OP_push_0); return;
    case OP_push_i8:
        p->desc = &desc_stencil_push_i32; p->imm32_0 = (int8_t)buf[pos + 1]; return;
    case OP_push_i16:
        p->desc = &desc_stencil_push_i32; p->imm32_0 = (int16_t)get_u16(buf + pos + 1); return;
    case OP_push_i32:
        p->desc = &desc_stencil_push_i32; p->imm32_0 = (int32_t)get_u32(buf + pos + 1); return;
    case OP_undefined:
        p->desc = &desc_stencil_push_special; p->imm32_0 = 0; p->imm32_1 = JS_TAG_UNDEFINED; return;
    case OP_null:
        p->desc = &desc_stencil_push_special; p->imm32_0 = 0; p->imm32_1 = JS_TAG_NULL; return;
    case OP_push_false:
        p->desc = &desc_stencil_push_special; p->imm32_0 = 0; p->imm32_1 = JS_TAG_BOOL; return;
    case OP_push_true:
        p->desc = &desc_stencil_push_special; p->imm32_0 = 1; p->imm32_1 = JS_TAG_BOOL; return;
    case OP_push_const8:
        p->desc = &desc_stencil_push_const; p->imm32_0 = buf[pos + 1]; return;
    case OP_push_const:
        p->desc = &desc_stencil_push_const; p->imm32_0 = (int32_t)get_u32(buf + pos + 1); return;

    case OP_get_loc0_loc1:
        p->desc = &desc_stencil_get_loc0_loc1; return;
    case OP_set_loc_uninitialized:
        p->desc = &desc_stencil_set_loc_uninit; p->imm32_0 = get_u16(buf + pos + 1);
        p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_get_loc_check:
        p->desc = &desc_stencil_get_loc_check; p->imm32_0 = get_u16(buf + pos + 1);
        p->imm32_1 = (int32_t)pos; p->helper_0 = (void *)qjs_jit_h_throw_uninit; return;
    case OP_put_loc_check:
        p->desc = &desc_stencil_put_loc_check; p->imm32_0 = get_u16(buf + pos + 1);
        p->imm32_1 = (int32_t)pos; p->helper_0 = (void *)qjs_jit_h_free_value;
        p->helper_1 = (void *)qjs_jit_h_throw_uninit; return;
    case OP_put_loc_check_init:
        p->desc = &desc_stencil_put_loc; p->imm32_0 = get_u16(buf + pos + 1);
        p->helper_0 = (void *)qjs_jit_h_free_value; return;

    case OP_get_loc0: case OP_get_loc1: case OP_get_loc2: case OP_get_loc3:
        p->desc = &desc_stencil_get_loc; p->imm32_0 = (int32_t)(op - OP_get_loc0); return;
    case OP_get_loc8:
        p->desc = &desc_stencil_get_loc; p->imm32_0 = buf[pos + 1]; return;
    case OP_get_loc:
        p->desc = &desc_stencil_get_loc; p->imm32_0 = get_u16(buf + pos + 1); return;

    case OP_put_loc0: case OP_put_loc1: case OP_put_loc2: case OP_put_loc3:
        p->desc = &desc_stencil_put_loc; p->imm32_0 = (int32_t)(op - OP_put_loc0);
        p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_put_loc8:
        p->desc = &desc_stencil_put_loc; p->imm32_0 = buf[pos + 1];
        p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_put_loc:
        p->desc = &desc_stencil_put_loc; p->imm32_0 = get_u16(buf + pos + 1);
        p->helper_0 = (void *)qjs_jit_h_free_value; return;

    case OP_set_loc0: case OP_set_loc1: case OP_set_loc2: case OP_set_loc3:
        p->desc = &desc_stencil_set_loc; p->imm32_0 = (int32_t)(op - OP_set_loc0);
        p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_set_loc8:
        p->desc = &desc_stencil_set_loc; p->imm32_0 = buf[pos + 1];
        p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_set_loc:
        p->desc = &desc_stencil_set_loc; p->imm32_0 = get_u16(buf + pos + 1);
        p->helper_0 = (void *)qjs_jit_h_free_value; return;

    case OP_get_arg0: case OP_get_arg1: case OP_get_arg2: case OP_get_arg3:
        p->desc = &desc_stencil_get_arg; p->imm32_0 = (int32_t)(op - OP_get_arg0); return;
    case OP_get_arg:
        p->desc = &desc_stencil_get_arg; p->imm32_0 = get_u16(buf + pos + 1); return;
    case OP_put_arg0: case OP_put_arg1: case OP_put_arg2: case OP_put_arg3:
        p->desc = &desc_stencil_put_arg; p->imm32_0 = (int32_t)(op - OP_put_arg0);
        p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_put_arg:
        p->desc = &desc_stencil_put_arg; p->imm32_0 = get_u16(buf + pos + 1);
        p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_set_arg0: case OP_set_arg1: case OP_set_arg2: case OP_set_arg3:
        p->desc = &desc_stencil_set_arg; p->imm32_0 = (int32_t)(op - OP_set_arg0);
        p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_set_arg:
        p->desc = &desc_stencil_set_arg; p->imm32_0 = get_u16(buf + pos + 1);
        p->helper_0 = (void *)qjs_jit_h_free_value; return;

    case OP_dup:
        p->desc = &desc_stencil_dup; return;
    case OP_drop:
        p->desc = &desc_stencil_drop; p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_swap:
        p->desc = &desc_stencil_swap; return;
    case OP_nip:
        p->desc = &desc_stencil_nip; p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_insert2:
        p->desc = &desc_stencil_insert2; return;
    case OP_insert3:
        p->desc = &desc_stencil_insert3; return;
    case OP_perm3:
        p->desc = &desc_stencil_perm3; return;
    case OP_rot3l:
        p->desc = &desc_stencil_rot3l; return;
    case OP_dup1:
        p->desc = &desc_stencil_dup1; return;
    case OP_dup2:
        p->desc = &desc_stencil_dup2; return;
    case OP_set_var_ref0: case OP_set_var_ref1: case OP_set_var_ref2: case OP_set_var_ref3:
        p->desc = &desc_stencil_set_var_ref; p->imm32_0 = (int32_t)(op - OP_set_var_ref0);
        p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_set_var_ref:
        p->desc = &desc_stencil_set_var_ref; p->imm32_0 = get_u16(buf + pos + 1);
        p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_put_var:
        p->desc = &desc_stencil_put_var; p->imm32_0 = (int32_t)get_u32(buf + pos + 1);
        p->imm32_1 = (int32_t)p->next_pc_off; p->helper_0 = (void *)qjs_jit_h_put_var; return;
    case OP_object:
        p->desc = &desc_stencil_object; p->helper_0 = (void *)qjs_jit_h_object; return;
    case OP_to_propkey:
        p->desc = &desc_stencil_to_propkey; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_to_propkey_slow; return;
    case OP_to_propkey2:
        p->desc = &desc_stencil_to_propkey2; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_to_propkey2_slow; return;
    case OP_instanceof:
        p->desc = &desc_stencil_instanceof; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_instanceof; return;
    case OP_typeof:
        p->desc = &desc_stencil_typeof; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_typeof; return;

    case OP_add:
        p->desc = &desc_stencil_add; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_add_slow; return;
    case OP_sub:
        p->desc = &desc_stencil_sub; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_sub_slow; return;
    case OP_mul:
        p->desc = &desc_stencil_mul; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_mul_slow; return;
    case OP_div:
        p->desc = &desc_stencil_div; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_div_slow; return;
    case OP_mod:
        p->desc = &desc_stencil_mod; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_mod_slow; return;
    case OP_shl:
        p->desc = &desc_stencil_shl; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_shl_slow; return;
    case OP_sar:
        p->desc = &desc_stencil_sar; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_sar_slow; return;
    case OP_shr:
        p->desc = &desc_stencil_shr; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_shr_slow; return;
    case OP_and:
        p->desc = &desc_stencil_and; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_and_slow; return;
    case OP_or:
        p->desc = &desc_stencil_or; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_or_slow; return;
    case OP_xor:
        p->desc = &desc_stencil_xor; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_xor_slow; return;
    case OP_inc_loc:
        p->desc = &desc_stencil_inc_loc; p->imm32_0 = buf[pos + 1]; p->imm32_1 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_inc_loc_slow; return;
    case OP_dec_loc:
        p->desc = &desc_stencil_dec_loc; p->imm32_0 = buf[pos + 1]; p->imm32_1 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_dec_loc_slow; return;
    case OP_add_loc:
        p->desc = &desc_stencil_add_loc; p->imm32_0 = buf[pos + 1]; p->imm32_1 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_add_loc_slow; return;

    case OP_lt:
        p->desc = &desc_stencil_lt; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_lt_slow; return;
    case OP_lte:
        p->desc = &desc_stencil_lte; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_lte_slow; return;
    case OP_gt:
        p->desc = &desc_stencil_gt; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_gt_slow; return;
    case OP_gte:
        p->desc = &desc_stencil_gte; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_gte_slow; return;
    case OP_push_this:
        p->desc = &desc_stencil_push_this; p->imm32_0 = (int32_t)pos; return;
    case OP_get_var_ref0: case OP_get_var_ref1: case OP_get_var_ref2: case OP_get_var_ref3:
        p->desc = &desc_stencil_get_var_ref; p->imm32_0 = (int32_t)(op - OP_get_var_ref0); return;
    case OP_get_var_ref:
        p->desc = &desc_stencil_get_var_ref; p->imm32_0 = get_u16(buf + pos + 1); return;
    case OP_put_var_ref0: case OP_put_var_ref1: case OP_put_var_ref2: case OP_put_var_ref3:
        p->desc = &desc_stencil_put_var_ref; p->imm32_0 = (int32_t)(op - OP_put_var_ref0);
        p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_put_var_ref:
        p->desc = &desc_stencil_put_var_ref; p->imm32_0 = get_u16(buf + pos + 1);
        p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_get_var:
        p->desc = &desc_stencil_get_var; p->imm32_0 = (int32_t)get_u32(buf + pos + 1);
        p->imm32_1 = (int32_t)p->next_pc_off; p->helper_0 = (void *)qjs_jit_h_get_var; return;
    case OP_is_undefined_or_null:
        p->desc = &desc_stencil_is_undefined_or_null; p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_is_null:
        p->desc = &desc_stencil_is_null; p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_is_undefined:
        p->desc = &desc_stencil_is_undefined; p->helper_0 = (void *)qjs_jit_h_free_value; return;
    case OP_eq:
        p->desc = &desc_stencil_eq; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_eq_slow; p->helper_1 = (void *)qjs_jit_h_free_value; return;
    case OP_neq:
        p->desc = &desc_stencil_neq; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_neq_slow; p->helper_1 = (void *)qjs_jit_h_free_value; return;

    case OP_strict_eq:
        p->desc = &desc_stencil_strict_eq; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_strict_eq_slow;
        p->helper_1 = (void *)qjs_jit_h_free_value; return;
    case OP_strict_neq:
        p->desc = &desc_stencil_strict_neq; p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_strict_neq_slow;
        p->helper_1 = (void *)qjs_jit_h_free_value; return;
    case OP_lnot:
        p->desc = &desc_stencil_lnot; p->helper_0 = (void *)qjs_jit_h_to_bool_slow; return;
    case OP_neg:
        p->desc = &desc_stencil_neg; p->imm32_0 = (int32_t)pos; return;
    case OP_not:
        p->desc = &desc_stencil_not; p->imm32_0 = (int32_t)pos; return;
    case OP_inc:
        p->desc = &desc_stencil_inc; p->imm32_0 = (int32_t)pos; return;
    case OP_dec:
        p->desc = &desc_stencil_dec; p->imm32_0 = (int32_t)pos; return;
    case OP_post_inc:
        p->desc = &desc_stencil_post_inc; p->imm32_0 = (int32_t)pos; return;
    case OP_post_dec:
        p->desc = &desc_stencil_post_dec; p->imm32_0 = (int32_t)pos; return;

    case OP_if_false8:
        p->desc = &desc_stencil_if_false;
        p->target_pc = (int32_t)(pos + 1) + (int8_t)buf[pos + 1];
        p->helper_0 = (void *)qjs_jit_h_to_bool_slow; return;
    case OP_if_false:
        p->desc = &desc_stencil_if_false;
        p->target_pc = (int32_t)(pos + 1) + (int32_t)get_u32(buf + pos + 1);
        p->helper_0 = (void *)qjs_jit_h_to_bool_slow; return;
    case OP_if_true8:
        p->desc = &desc_stencil_if_true;
        p->target_pc = (int32_t)(pos + 1) + (int8_t)buf[pos + 1];
        p->helper_0 = (void *)qjs_jit_h_to_bool_slow; return;
    case OP_if_true:
        p->desc = &desc_stencil_if_true;
        p->target_pc = (int32_t)(pos + 1) + (int32_t)get_u32(buf + pos + 1);
        p->helper_0 = (void *)qjs_jit_h_to_bool_slow; return;
    case OP_goto8: {
        int32_t diff = (int8_t)buf[pos + 1];
        p->target_pc = (int32_t)(pos + 1) + diff;
        if (diff < 0) {
            p->desc = &desc_stencil_goto_back;
            p->imm64_0 = (uint64_t)(uintptr_t)&rt->interrupt_handler;
            p->helper_0 = (void *)qjs_jit_h_poll_interrupt;
        } else {
            p->desc = &desc_stencil_goto;
        }
        return;
    }
    case OP_goto16: {
        int32_t diff = (int16_t)get_u16(buf + pos + 1);
        p->target_pc = (int32_t)(pos + 1) + diff;
        if (diff < 0) {
            p->desc = &desc_stencil_goto_back;
            p->imm64_0 = (uint64_t)(uintptr_t)&rt->interrupt_handler;
            p->helper_0 = (void *)qjs_jit_h_poll_interrupt;
        } else {
            p->desc = &desc_stencil_goto;
        }
        return;
    }
    case OP_goto: {
        int32_t diff = (int32_t)get_u32(buf + pos + 1);
        p->target_pc = (int32_t)(pos + 1) + diff;
        if (diff < 0) {
            p->desc = &desc_stencil_goto_back;
            p->imm64_0 = (uint64_t)(uintptr_t)&rt->interrupt_handler;
            p->helper_0 = (void *)qjs_jit_h_poll_interrupt;
        } else {
            p->desc = &desc_stencil_goto;
        }
        return;
    }

    case OP_get_field:
    case OP_get_field2:
    case OP_put_field: {
        if (b->ic_table && b->ic_pc_map && b->ic_pc_map[pos] != 0) {
            QjsInlineCache *ic = &b->ic_table[b->ic_pc_map[pos] - 1];
            bool is_mono = (ic->entries[0].shape_id != 0 &&
                            ic->entries[0].proto_epoch == 0 &&
                            ic->entries[1].shape_id == 0);
            p->helper_1 = (void *)qjs_jit_h_free_value;
            if (op == OP_get_field) {
                p->helper_0 = (void *)qjs_jit_h_get_field_slow;
                if (is_mono) {
                    p->desc = &desc_stencil_get_field_mono;
                    p->imm32_0 = (int32_t)ic->entries[0].prop_idx;
                    p->imm64_0 = ic->entries[0].shape_id;
                    p->imm64_1 = (uint64_t)(uintptr_t)ic;
                } else {
                    p->desc = &desc_stencil_get_field;
                    p->imm64_0 = (uint64_t)(uintptr_t)ic;
                    p->imm64_1 = (uint64_t)(uintptr_t)&rt->proto_epoch;
                }
            } else if (op == OP_get_field2) {
                p->desc = &desc_stencil_get_field2;
                p->helper_0 = (void *)qjs_jit_h_get_field2_slow;
                p->imm64_0 = (uint64_t)(uintptr_t)ic;
                p->imm64_1 = (uint64_t)(uintptr_t)&rt->proto_epoch;
            } else {
                p->helper_0 = (void *)qjs_jit_h_put_field_slow;
                if (is_mono) {
                    p->desc = &desc_stencil_put_field_mono;
                    p->imm32_0 = (int32_t)ic->entries[0].prop_idx;
                    p->imm64_0 = ic->entries[0].shape_id;
                    p->imm64_1 = (uint64_t)(uintptr_t)ic;
                } else {
                    p->desc = &desc_stencil_put_field;
                    p->imm64_0 = (uint64_t)(uintptr_t)ic;
                    p->imm64_1 = (uint64_t)(uintptr_t)&rt->proto_epoch;
                }
            }
            return;
        }
        break;
    }

    case OP_get_array_el:
        p->desc = &desc_stencil_get_array_el;
        p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_get_array_el_slow;
        p->helper_1 = (void *)qjs_jit_h_free_value;
        return;
    case OP_put_array_el:
        p->desc = &desc_stencil_put_array_el;
        p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_put_array_el_slow;
        p->helper_1 = (void *)qjs_jit_h_free_value;
        return;
    case OP_get_length:
        p->desc = &desc_stencil_get_length;
        p->imm32_0 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_get_length_slow;
        p->helper_1 = (void *)qjs_jit_h_free_value;
        return;

    case OP_call0: case OP_call1: case OP_call2: case OP_call3:
        p->desc = &desc_stencil_call;
        p->imm32_0 = (int32_t)(op - OP_call0);
        p->imm32_1 = (int32_t)p->next_pc_off;
        p->imm64_0 = (uint64_t)(uintptr_t)&rt->current_stack_frame;
        p->imm64_1 = (uint64_t)(uintptr_t)&rt->stack_limit;
        p->helper_0 = (void *)qjs_jit_h_call;
        p->helper_1 = (void *)qjs_jit_h_free_value;
        return;
    case OP_call:
        p->desc = &desc_stencil_call;
        p->imm32_0 = (int32_t)get_u16(buf + pos + 1);
        p->imm32_1 = (int32_t)p->next_pc_off;
        p->imm64_0 = (uint64_t)(uintptr_t)&rt->current_stack_frame;
        p->imm64_1 = (uint64_t)(uintptr_t)&rt->stack_limit;
        p->helper_0 = (void *)qjs_jit_h_call;
        p->helper_1 = (void *)qjs_jit_h_free_value;
        return;
    case OP_call_method:
        p->desc = &desc_stencil_call_method;
        p->imm32_0 = (int32_t)get_u16(buf + pos + 1);
        p->imm32_1 = (int32_t)p->next_pc_off;
        p->imm64_0 = (uint64_t)(uintptr_t)&rt->current_stack_frame;
        p->imm64_1 = (uint64_t)(uintptr_t)&rt->stack_limit;
        p->helper_0 = (void *)qjs_jit_h_call_method;
        p->helper_1 = (void *)qjs_jit_h_free_value;
        return;
    case OP_tail_call:
        p->desc = &desc_stencil_tail_call;
        p->imm32_0 = (int32_t)get_u16(buf + pos + 1);
        p->imm32_1 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_call;
        return;
    case OP_tail_call_method:
        p->desc = &desc_stencil_tail_call_method;
        p->imm32_0 = (int32_t)get_u16(buf + pos + 1);
        p->imm32_1 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_call_method;
        return;
    case OP_call_constructor:
        p->desc = &desc_stencil_call_constructor;
        p->imm32_0 = (int32_t)get_u16(buf + pos + 1);
        p->imm32_1 = (int32_t)p->next_pc_off;
        p->helper_0 = (void *)qjs_jit_h_call_constructor;
        return;

    case OP_array_from:
        p->desc = &desc_stencil_array_from;
        p->imm32_0 = (int32_t)get_u16(buf + pos + 1);
        p->helper_0 = (void *)qjs_jit_h_array_from;
        return;
    case OP_define_field:
        p->desc = &desc_stencil_define_field;
        p->imm32_0 = (int32_t)get_u32(buf + pos + 1);
        p->helper_0 = (void *)qjs_jit_h_define_field;
        return;
    case OP_push_atom_value:
        p->desc = &desc_stencil_push_atom_value;
        p->imm32_0 = (int32_t)get_u32(buf + pos + 1);
        p->helper_0 = (void *)qjs_jit_h_push_atom_value;
        return;
    case OP_push_empty_string:
        p->desc = &desc_stencil_push_empty_string;
        p->helper_0 = (void *)qjs_jit_h_push_empty_string;
        return;
    case OP_fclosure8:
        p->desc = &desc_stencil_fclosure;
        p->imm32_0 = buf[pos + 1];
        p->helper_0 = (void *)qjs_jit_h_fclosure;
        return;
    case OP_fclosure:
        p->desc = &desc_stencil_fclosure;
        p->imm32_0 = (int32_t)get_u32(buf + pos + 1);
        p->helper_0 = (void *)qjs_jit_h_fclosure;
        return;
    case OP_regexp:
        p->desc = &desc_stencil_regexp;
        p->helper_0 = (void *)qjs_jit_h_regexp;
        return;
    case OP_special_object: {
        uint8_t arg = buf[pos + 1];
        if (arg == OP_SPECIAL_OBJECT_THIS_FUNC || arg == OP_SPECIAL_OBJECT_HOME_OBJECT ||
            arg == OP_SPECIAL_OBJECT_VAR_OBJECT ||
            (arg == OP_SPECIAL_OBJECT_ARGUMENTS && b->arg_count == 0)) {
            p->desc = &desc_stencil_special_object;
            p->imm32_0 = arg;
            p->helper_0 = (void *)qjs_jit_h_special_object;
            return;
        }
        break;
    }

    default:
        break;
    }

    /* Fallback: clean bailout to interpreter at exact (pos, sp) */
    p->desc = &desc_stencil_bailout;
    p->imm32_0 = (int32_t)pos;
}

static inline bool qjs_jit_decode_get_loc(const uint8_t *buf, uint32_t pos, int32_t *idx_out, uint32_t *sz_out)
{
    uint8_t op = buf[pos];
    if (op >= OP_get_loc0 && op <= OP_get_loc3) {
        *idx_out = (int32_t)(op - OP_get_loc0);
        *sz_out = 1;
        return true;
    }
    if (op == OP_get_loc8) {
        *idx_out = buf[pos + 1];
        *sz_out = 2;
        return true;
    }
    if (op == OP_get_loc) {
        *idx_out = get_u16(buf + pos + 1);
        *sz_out = 3;
        return true;
    }
    return false;
}

static inline bool qjs_jit_decode_get_arg(const uint8_t *buf, uint32_t pos, int32_t *idx_out, uint32_t *sz_out)
{
    uint8_t op = buf[pos];
    if (op >= OP_get_arg0 && op <= OP_get_arg3) {
        *idx_out = (int32_t)(op - OP_get_arg0);
        *sz_out = 1;
        return true;
    }
    if (op == OP_get_arg) {
        *idx_out = get_u16(buf + pos + 1);
        *sz_out = 3;
        return true;
    }
    return false;
}

static inline bool qjs_jit_decode_push_i32(const uint8_t *buf, uint32_t pos, int32_t *val_out, uint32_t *sz_out)
{
    uint8_t op = buf[pos];
    if (op == OP_push_minus1) {
        *val_out = -1; *sz_out = 1; return true;
    }
    if (op >= OP_push_0 && op <= OP_push_7) {
        *val_out = (int32_t)(op - OP_push_0); *sz_out = 1; return true;
    }
    if (op == OP_push_i8) {
        *val_out = (int8_t)buf[pos + 1]; *sz_out = 2; return true;
    }
    if (op == OP_push_i16) {
        *val_out = (int16_t)get_u16(buf + pos + 1); *sz_out = 3; return true;
    }
    if (op == OP_push_i32) {
        *val_out = (int32_t)get_u32(buf + pos + 1); *sz_out = 5; return true;
    }
    return false;
}

static inline bool qjs_jit_decode_if_branch(const uint8_t *buf, uint32_t pos,
                                            bool *is_true_out, int32_t *target_out, uint32_t *sz_out)
{
    uint8_t op = buf[pos];
    if (op == OP_if_false8) {
        *is_true_out = false;
        *target_out = (int32_t)(pos + 1) + (int8_t)buf[pos + 1];
        *sz_out = 2;
        return true;
    }
    if (op == OP_if_false) {
        *is_true_out = false;
        *target_out = (int32_t)(pos + 1) + (int32_t)get_u32(buf + pos + 1);
        *sz_out = 5;
        return true;
    }
    if (op == OP_if_true8) {
        *is_true_out = true;
        *target_out = (int32_t)(pos + 1) + (int8_t)buf[pos + 1];
        *sz_out = 2;
        return true;
    }
    if (op == OP_if_true) {
        *is_true_out = true;
        *target_out = (int32_t)(pos + 1) + (int32_t)get_u32(buf + pos + 1);
        *sz_out = 5;
        return true;
    }
    return false;
}

/* Try to fuse 2 or 3 consecutive bytecodes starting at pos.
   Returns total fused bytecode bytes (> 0) on success, 0 if no fusion applies. */
static uint32_t qjs_jit_try_fuse(JSRuntime *rt, JSFunctionBytecode *b,
                                 uint32_t pos, uint32_t len, const uint8_t *is_target,
                                 QjsInsnPlan *p)
{
    const uint8_t *buf = b->byte_code_buf;
    uint8_t op1 = buf[pos];
    uint32_t sz1 = (uint32_t)short_opcode_info(op1).size;
    uint32_t pos2 = pos + sz1;
    if (pos2 >= len || is_target[pos2])
        return 0;

    uint8_t op2 = buf[pos2];
    uint32_t sz2 = (uint32_t)short_opcode_info(op2).size;
    uint32_t pos3 = pos2 + sz2;
    bool has3 = (pos3 < len && !is_target[pos3]);

    int32_t idx1 = 0, idx2 = 0, k = 0;
    uint32_t dsz1 = 0, dsz2 = 0;

    /* ---- 3-instruction fusions ---- */
    if (has3) {
        uint8_t op3 = buf[pos3];
        uint32_t sz3 = (uint32_t)short_opcode_info(op3).size;
        uint32_t end3 = pos3 + sz3;

        /* get_loc + get_loc + get_array_el */
        if (op3 == OP_get_array_el &&
            qjs_jit_decode_get_loc(buf, pos, &idx1, &dsz1) &&
            qjs_jit_decode_get_loc(buf, pos2, &idx2, &dsz2)) {
            memset(p, 0, sizeof(*p));
            p->pc_off = pos;
            p->next_pc_off = end3;
            p->target_pc = -1;
            p->desc = &desc_stencil_get_loc_get_loc_get_array_el;
            p->imm32_0 = idx1;
            p->imm32_1 = idx2;
            p->imm64_0 = (uint64_t)end3;
            p->helper_0 = (void *)qjs_jit_h_get_array_el_slow;
            return end3 - pos;
        }
        /* get_arg + get_loc + get_array_el */
        if (op3 == OP_get_array_el &&
            qjs_jit_decode_get_arg(buf, pos, &idx1, &dsz1) &&
            qjs_jit_decode_get_loc(buf, pos2, &idx2, &dsz2)) {
            memset(p, 0, sizeof(*p));
            p->pc_off = pos;
            p->next_pc_off = end3;
            p->target_pc = -1;
            p->desc = &desc_stencil_get_arg_get_loc_get_array_el;
            p->imm32_0 = idx1;
            p->imm32_1 = idx2;
            p->imm64_0 = (uint64_t)end3;
            p->helper_0 = (void *)qjs_jit_h_get_array_el_slow;
            return end3 - pos;
        }
        /* get_loc + push_i32 + add/sub */
        if ((op3 == OP_add || op3 == OP_sub) &&
            qjs_jit_decode_get_loc(buf, pos, &idx1, &dsz1) &&
            qjs_jit_decode_push_i32(buf, pos2, &k, &dsz2)) {
            memset(p, 0, sizeof(*p));
            p->pc_off = pos;
            p->next_pc_off = end3;
            p->target_pc = -1;
            p->imm32_0 = idx1;
            p->imm32_1 = k;
            p->imm64_0 = (uint64_t)end3;
            if (op3 == OP_add) {
                p->desc = &desc_stencil_get_loc_push_i32_add;
                p->helper_0 = (void *)qjs_jit_h_add_slow;
            } else {
                p->desc = &desc_stencil_get_loc_push_i32_sub;
                p->helper_0 = (void *)qjs_jit_h_sub_slow;
            }
            return end3 - pos;
        }
    }

    /* ---- 2-instruction fusions ---- */
    uint32_t end2 = pos3;

    /* push_this + get_field / get_field2 */
    if (op1 == OP_push_this && (op2 == OP_get_field || op2 == OP_get_field2) &&
        b->ic_table && b->ic_pc_map && b->ic_pc_map[pos2] != 0) {
        QjsInlineCache *ic = &b->ic_table[b->ic_pc_map[pos2] - 1];
        memset(p, 0, sizeof(*p));
        p->pc_off = pos;
        p->next_pc_off = end2;
        p->target_pc = -1;
        p->imm32_0 = (int32_t)pos;
        if (op2 == OP_get_field) {
            p->helper_0 = (void *)qjs_jit_h_get_field_slow;
            if (ic->entries[0].shape_id != 0 && ic->entries[0].proto_epoch == 0 && ic->entries[1].shape_id == 0) {
                p->desc = &desc_stencil_push_this_get_field_mono;
                p->imm32_1 = (int32_t)ic->entries[0].prop_idx;
                p->imm64_0 = ic->entries[0].shape_id;
                p->imm64_1 = (uint64_t)(uintptr_t)ic;
            } else {
                p->desc = &desc_stencil_push_this_get_field;
                p->imm64_0 = (uint64_t)(uintptr_t)ic;
                p->imm64_1 = (uint64_t)(uintptr_t)&rt->proto_epoch;
            }
        } else {
            p->desc = &desc_stencil_push_this_get_field2;
            p->helper_0 = (void *)qjs_jit_h_get_field2_slow;
            p->imm64_0 = (uint64_t)(uintptr_t)ic;
            p->imm64_1 = (uint64_t)(uintptr_t)&rt->proto_epoch;
        }
        return end2 - pos;
    }

    /* get_loc + get_field / get_field2 / get_length / get_array_el */
    if (qjs_jit_decode_get_loc(buf, pos, &idx1, &dsz1)) {
        if ((op2 == OP_get_field || op2 == OP_get_field2) &&
            b->ic_table && b->ic_pc_map && b->ic_pc_map[pos2] != 0) {
            QjsInlineCache *ic = &b->ic_table[b->ic_pc_map[pos2] - 1];
            memset(p, 0, sizeof(*p));
            p->pc_off = pos;
            p->next_pc_off = end2;
            p->target_pc = -1;
            p->imm32_0 = idx1;
            if (op2 == OP_get_field) {
                p->helper_0 = (void *)qjs_jit_h_get_field_slow;
                if (ic->entries[0].shape_id != 0 && ic->entries[0].proto_epoch == 0 && ic->entries[1].shape_id == 0) {
                    p->desc = &desc_stencil_get_loc_get_field_mono;
                    p->imm32_1 = (int32_t)ic->entries[0].prop_idx;
                    p->imm64_0 = ic->entries[0].shape_id;
                    p->imm64_1 = (uint64_t)(uintptr_t)ic;
                } else {
                    p->desc = &desc_stencil_get_loc_get_field;
                    p->imm64_0 = (uint64_t)(uintptr_t)ic;
                    p->imm64_1 = (uint64_t)(uintptr_t)&rt->proto_epoch;
                }
            } else {
                p->desc = &desc_stencil_get_loc_get_field2;
                p->helper_0 = (void *)qjs_jit_h_get_field2_slow;
                p->imm64_0 = (uint64_t)(uintptr_t)ic;
                p->imm64_1 = (uint64_t)(uintptr_t)&rt->proto_epoch;
            }
            return end2 - pos;
        }
        if (op2 == OP_get_length) {
            memset(p, 0, sizeof(*p));
            p->pc_off = pos;
            p->next_pc_off = end2;
            p->target_pc = -1;
            p->desc = &desc_stencil_get_loc_get_length;
            p->imm32_0 = idx1;
            p->imm32_1 = (int32_t)end2;
            p->helper_0 = (void *)qjs_jit_h_get_length_slow;
            return end2 - pos;
        }
        if (op2 == OP_get_array_el) {
            memset(p, 0, sizeof(*p));
            p->pc_off = pos;
            p->next_pc_off = end2;
            p->target_pc = -1;
            p->desc = &desc_stencil_get_loc_get_array_el;
            p->imm32_0 = idx1;
            p->imm32_1 = (int32_t)end2;
            p->helper_0 = (void *)qjs_jit_h_get_array_el_slow;
            p->helper_1 = (void *)qjs_jit_h_free_value;
            return end2 - pos;
        }
    }

    /* get_arg + get_field / get_length */
    if (qjs_jit_decode_get_arg(buf, pos, &idx1, &dsz1)) {
        if (op2 == OP_get_field &&
            b->ic_table && b->ic_pc_map && b->ic_pc_map[pos2] != 0) {
            QjsInlineCache *ic = &b->ic_table[b->ic_pc_map[pos2] - 1];
            memset(p, 0, sizeof(*p));
            p->pc_off = pos;
            p->next_pc_off = end2;
            p->target_pc = -1;
            p->desc = &desc_stencil_get_arg_get_field;
            p->imm32_0 = idx1;
            p->imm64_0 = (uint64_t)(uintptr_t)ic;
            p->imm64_1 = (uint64_t)(uintptr_t)&rt->proto_epoch;
            p->helper_0 = (void *)qjs_jit_h_get_field_slow;
            return end2 - pos;
        }
        if (op2 == OP_get_length) {
            memset(p, 0, sizeof(*p));
            p->pc_off = pos;
            p->next_pc_off = end2;
            p->target_pc = -1;
            p->desc = &desc_stencil_get_arg_get_length;
            p->imm32_0 = idx1;
            p->imm32_1 = (int32_t)end2;
            p->helper_0 = (void *)qjs_jit_h_get_length_slow;
            return end2 - pos;
        }
    }

    /* push_i32 + add / and / or */
    if ((op2 == OP_add || op2 == OP_and || op2 == OP_or) &&
        qjs_jit_decode_push_i32(buf, pos, &k, &dsz1)) {
        memset(p, 0, sizeof(*p));
        p->pc_off = pos;
        p->next_pc_off = end2;
        p->target_pc = -1;
        p->imm32_0 = k;
        p->imm32_1 = (int32_t)end2;
        if (op2 == OP_add) {
            p->desc = &desc_stencil_push_i32_add;
            p->helper_0 = (void *)qjs_jit_h_add_slow;
        } else if (op2 == OP_and) {
            p->desc = &desc_stencil_push_i32_and;
            p->helper_0 = (void *)qjs_jit_h_and_slow;
        } else {
            p->desc = &desc_stencil_push_i32_or;
            p->helper_0 = (void *)qjs_jit_h_or_slow;
        }
        return end2 - pos;
    }

    /* compare + if_false / if_true */
    bool is_true = false;
    int32_t target_pc = -1;
    if (qjs_jit_decode_if_branch(buf, pos2, &is_true, &target_pc, &dsz2)) {
        const QjsStencilDesc *d = NULL;
        void *h0 = NULL, *h1 = NULL;
        switch (op1) {
        case OP_lt:
            d = is_true ? &desc_stencil_lt_if_true : &desc_stencil_lt_if_false;
            h0 = (void *)qjs_jit_h_lt_slow; break;
        case OP_lte:
            d = is_true ? &desc_stencil_lte_if_true : &desc_stencil_lte_if_false;
            h0 = (void *)qjs_jit_h_lte_slow; break;
        case OP_gt:
            d = is_true ? &desc_stencil_gt_if_true : &desc_stencil_gt_if_false;
            h0 = (void *)qjs_jit_h_gt_slow; break;
        case OP_gte:
            d = is_true ? &desc_stencil_gte_if_true : &desc_stencil_gte_if_false;
            h0 = (void *)qjs_jit_h_gte_slow; break;
        case OP_strict_eq:
            d = is_true ? &desc_stencil_strict_eq_if_true : &desc_stencil_strict_eq_if_false;
            h0 = (void *)qjs_jit_h_strict_eq_slow; h1 = (void *)qjs_jit_h_free_value; break;
        case OP_strict_neq:
            d = is_true ? &desc_stencil_strict_neq_if_true : &desc_stencil_strict_neq_if_false;
            h0 = (void *)qjs_jit_h_strict_neq_slow; h1 = (void *)qjs_jit_h_free_value; break;
        case OP_eq:
            d = is_true ? &desc_stencil_eq_if_true : &desc_stencil_eq_if_false;
            h0 = (void *)qjs_jit_h_eq_slow; h1 = (void *)qjs_jit_h_free_value; break;
        case OP_neq:
            d = is_true ? &desc_stencil_neq_if_true : &desc_stencil_neq_if_false;
            h0 = (void *)qjs_jit_h_neq_slow; h1 = (void *)qjs_jit_h_free_value; break;
        default:
            break;
        }
        if (d) {
            memset(p, 0, sizeof(*p));
            p->pc_off = pos;
            p->next_pc_off = end2;
            p->target_pc = target_pc;
            p->desc = d;
            p->imm32_0 = (int32_t)pos2; /* next_pc_off of cmp op */
            p->helper_0 = h0;
            p->helper_1 = h1;
            return end2 - pos;
        }
    }

    return 0;
}

/* TOS caching stencil mapping tables */
static const QjsStencilDesc *qjs_jit_tos_s0_to_s1(const QjsStencilDesc *d)
{
    if (d == &desc_stencil_push_i32) return &desc_stencil_push_i32_tos;
    if (d == &desc_stencil_push_special) return &desc_stencil_push_special_tos;
    if (d == &desc_stencil_push_const) return &desc_stencil_push_const_tos;
    if (d == &desc_stencil_get_loc) return &desc_stencil_get_loc_tos;
    if (d == &desc_stencil_get_loc_check) return &desc_stencil_get_loc_check_tos;
    if (d == &desc_stencil_get_arg) return &desc_stencil_get_arg_tos;
    if (d == &desc_stencil_push_this) return &desc_stencil_push_this_tos;
    if (d == &desc_stencil_get_var_ref) return &desc_stencil_get_var_ref_tos;
    if (d == &desc_stencil_push_this_get_field) return &desc_stencil_push_this_get_field_tos;
    if (d == &desc_stencil_push_this_get_field_mono) return &desc_stencil_push_this_get_field_mono_tos;
    if (d == &desc_stencil_get_loc_get_field) return &desc_stencil_get_loc_get_field_tos;
    if (d == &desc_stencil_get_loc_get_field_mono) return &desc_stencil_get_loc_get_field_mono_tos;
    if (d == &desc_stencil_get_arg_get_field) return &desc_stencil_get_arg_get_field_tos;
    if (d == &desc_stencil_get_loc_get_length) return &desc_stencil_get_loc_get_length_tos;
    if (d == &desc_stencil_get_arg_get_length) return &desc_stencil_get_arg_get_length_tos;
    if (d == &desc_stencil_get_loc_get_loc_get_array_el) return &desc_stencil_get_loc_get_loc_get_array_el_tos;
    if (d == &desc_stencil_get_arg_get_loc_get_array_el) return &desc_stencil_get_arg_get_loc_get_array_el_tos;
    if (d == &desc_stencil_get_loc_push_i32_add) return &desc_stencil_get_loc_push_i32_add_tos;
    if (d == &desc_stencil_get_loc_push_i32_sub) return &desc_stencil_get_loc_push_i32_sub_tos;
    if (d == &desc_stencil_call) return &desc_stencil_call_tos;
    if (d == &desc_stencil_call_method) return &desc_stencil_call_method_tos;
    return NULL;
}

static const QjsStencilDesc *qjs_jit_tos_s1_to_s1(const QjsStencilDesc *d)
{
    if (d == &desc_stencil_push_i32) return &desc_stencil_push_i32_s1;
    if (d == &desc_stencil_push_const) return &desc_stencil_push_const_s1;
    if (d == &desc_stencil_get_loc) return &desc_stencil_get_loc_s1;
    if (d == &desc_stencil_get_loc_check) return &desc_stencil_get_loc_check_s1;
    if (d == &desc_stencil_get_arg) return &desc_stencil_get_arg_s1;
    if (d == &desc_stencil_get_loc_get_field) return &desc_stencil_get_loc_get_field_s1;
    if (d == &desc_stencil_get_loc_get_field_mono) return &desc_stencil_get_loc_get_field_mono_s1;
    if (d == &desc_stencil_push_this_get_field) return &desc_stencil_push_this_get_field_s1;
    if (d == &desc_stencil_push_this_get_field_mono) return &desc_stencil_push_this_get_field_mono_s1;
    if (d == &desc_stencil_get_loc_get_length) return &desc_stencil_get_loc_get_length_s1;
    if (d == &desc_stencil_get_arg_get_length) return &desc_stencil_get_arg_get_length_s1;
    if (d == &desc_stencil_get_loc_get_loc_get_array_el) return &desc_stencil_get_loc_get_loc_get_array_el_s1;
    if (d == &desc_stencil_get_arg_get_loc_get_array_el) return &desc_stencil_get_arg_get_loc_get_array_el_s1;
    if (d == &desc_stencil_add) return &desc_stencil_add_s1;
    if (d == &desc_stencil_sub) return &desc_stencil_sub_s1;
    if (d == &desc_stencil_mul) return &desc_stencil_mul_s1;
    if (d == &desc_stencil_div) return &desc_stencil_div_s1;
    if (d == &desc_stencil_mod) return &desc_stencil_mod_s1;
    if (d == &desc_stencil_shl) return &desc_stencil_shl_s1;
    if (d == &desc_stencil_sar) return &desc_stencil_sar_s1;
    if (d == &desc_stencil_shr) return &desc_stencil_shr_s1;
    if (d == &desc_stencil_and) return &desc_stencil_and_s1;
    if (d == &desc_stencil_or) return &desc_stencil_or_s1;
    if (d == &desc_stencil_xor) return &desc_stencil_xor_s1;
    if (d == &desc_stencil_push_i32_add) return &desc_stencil_push_i32_add_s1;
    if (d == &desc_stencil_push_i32_and) return &desc_stencil_push_i32_and_s1;
    if (d == &desc_stencil_push_i32_or) return &desc_stencil_push_i32_or_s1;
    if (d == &desc_stencil_get_field) return &desc_stencil_get_field_s1;
    if (d == &desc_stencil_get_field_mono) return &desc_stencil_get_field_mono_s1;
    if (d == &desc_stencil_get_length) return &desc_stencil_get_length_s1;
    if (d == &desc_stencil_get_array_el) return &desc_stencil_get_array_el_s1;
    if (d == &desc_stencil_get_loc_get_array_el) return &desc_stencil_get_loc_get_array_el_s1;
    if (d == &desc_stencil_set_loc) return &desc_stencil_set_loc_s1;
    if (d == &desc_stencil_set_arg) return &desc_stencil_set_arg_s1;
    if (d == &desc_stencil_dup) return &desc_stencil_dup_s1;
    if (d == &desc_stencil_lnot) return &desc_stencil_lnot_s1;
    if (d == &desc_stencil_neg) return &desc_stencil_neg_s1;
    if (d == &desc_stencil_not) return &desc_stencil_not_s1;
    if (d == &desc_stencil_inc) return &desc_stencil_inc_s1;
    if (d == &desc_stencil_dec) return &desc_stencil_dec_s1;
    return NULL;
}

static const QjsStencilDesc *qjs_jit_tos_s1_to_s0(const QjsStencilDesc *d)
{
    if (d == &desc_stencil_return) return &desc_stencil_return_s1;
    if (d == &desc_stencil_put_loc) return &desc_stencil_put_loc_s1;
    if (d == &desc_stencil_put_loc_check) return &desc_stencil_put_loc_check_s1;
    if (d == &desc_stencil_define_field) return &desc_stencil_define_field_s1;
    if (d == &desc_stencil_put_arg) return &desc_stencil_put_arg_s1;
    if (d == &desc_stencil_put_var_ref) return &desc_stencil_put_var_ref_s1;
    if (d == &desc_stencil_add_loc) return &desc_stencil_add_loc_s1;
    if (d == &desc_stencil_drop) return &desc_stencil_drop_s1;
    if (d == &desc_stencil_put_field) return &desc_stencil_put_field_s1;
    if (d == &desc_stencil_put_field_mono) return &desc_stencil_put_field_mono_s1;
    if (d == &desc_stencil_put_array_el) return &desc_stencil_put_array_el_s1;
    if (d == &desc_stencil_if_false) return &desc_stencil_if_false_s1;
    if (d == &desc_stencil_if_true) return &desc_stencil_if_true_s1;
    if (d == &desc_stencil_lt_if_false) return &desc_stencil_lt_if_false_s1;
    if (d == &desc_stencil_lt_if_true) return &desc_stencil_lt_if_true_s1;
    if (d == &desc_stencil_lte_if_false) return &desc_stencil_lte_if_false_s1;
    if (d == &desc_stencil_lte_if_true) return &desc_stencil_lte_if_true_s1;
    if (d == &desc_stencil_gt_if_false) return &desc_stencil_gt_if_false_s1;
    if (d == &desc_stencil_gt_if_true) return &desc_stencil_gt_if_true_s1;
    if (d == &desc_stencil_gte_if_false) return &desc_stencil_gte_if_false_s1;
    if (d == &desc_stencil_gte_if_true) return &desc_stencil_gte_if_true_s1;
    if (d == &desc_stencil_strict_eq_if_false) return &desc_stencil_strict_eq_if_false_s1;
    if (d == &desc_stencil_strict_eq_if_true) return &desc_stencil_strict_eq_if_true_s1;
    if (d == &desc_stencil_strict_neq_if_false) return &desc_stencil_strict_neq_if_false_s1;
    if (d == &desc_stencil_strict_neq_if_true) return &desc_stencil_strict_neq_if_true_s1;
    if (d == &desc_stencil_eq_if_false) return &desc_stencil_eq_if_false_s1;
    if (d == &desc_stencil_eq_if_true) return &desc_stencil_eq_if_true_s1;
    if (d == &desc_stencil_neq_if_false) return &desc_stencil_neq_if_false_s1;
    if (d == &desc_stencil_neq_if_true) return &desc_stencil_neq_if_true_s1;
    return NULL;
}

static inline bool qjs_jit_decode_get_loc_any(const uint8_t *buf, uint32_t pos, int32_t *idx_out, uint32_t *sz_out)
{
    if (qjs_jit_decode_get_loc(buf, pos, idx_out, sz_out))
        return true;
    if (buf[pos] == OP_get_loc_check) {
        *idx_out = get_u16(buf + pos + 1);
        *sz_out = 3;
        return true;
    }
    return false;
}

static inline bool qjs_jit_decode_put_loc(const uint8_t *buf, uint32_t pos, int32_t *idx_out, uint32_t *sz_out)
{
    uint8_t op = buf[pos];
    if (op >= OP_put_loc0 && op <= OP_put_loc3) {
        *idx_out = (int32_t)(op - OP_put_loc0);
        *sz_out = 1;
        return true;
    }
    if (op == OP_put_loc8) {
        *idx_out = buf[pos + 1];
        *sz_out = 2;
        return true;
    }
    if (op == OP_put_loc || op == OP_put_loc_check) {
        *idx_out = get_u16(buf + pos + 1);
        *sz_out = 3;
        return true;
    }
    return false;
}

/* Matches put_loc/put_loc_check OR dup + put_loc/put_loc_check + drop */
static inline bool qjs_jit_decode_store_loc_any(const uint8_t *buf, uint32_t pos, uint32_t len,
                                                const uint8_t *is_target, int32_t *idx_out, uint32_t *sz_out)
{
    if (qjs_jit_decode_put_loc(buf, pos, idx_out, sz_out))
        return true;
    if (buf[pos] == OP_dup) {
        uint32_t p2 = pos + 1, sz2 = 0;
        if (p2 < len && !is_target[p2] && qjs_jit_decode_put_loc(buf, p2, idx_out, &sz2)) {
            uint32_t p3 = p2 + sz2;
            if (p3 < len && !is_target[p3] && buf[p3] == OP_drop) {
                *sz_out = (p3 + 1) - pos;
                return true;
            }
        }
    }
    return false;
}

/* Matches inc_loc(i) OR get_loc_any(i) + post_inc/inc + put_loc(i) + drop */
static inline bool qjs_jit_decode_inc_loc_any(const uint8_t *buf, uint32_t pos, uint32_t len,
                                              const uint8_t *is_target, int32_t expected_idx, uint32_t *sz_out)
{
    if (buf[pos] == OP_inc_loc && (int32_t)buf[pos + 1] == expected_idx) {
        *sz_out = 2;
        return true;
    }
    int32_t g_idx = 0, p_idx = 0;
    uint32_t sz1 = 0, sz2 = 0;
    if (qjs_jit_decode_get_loc_any(buf, pos, &g_idx, &sz1) && g_idx == expected_idx) {
        uint32_t p2 = pos + sz1;
        if (p2 < len && !is_target[p2] && (buf[p2] == OP_post_inc || buf[p2] == OP_inc)) {
            uint32_t p3 = p2 + 1;
            if (p3 < len && !is_target[p3] && qjs_jit_decode_put_loc(buf, p3, &p_idx, &sz2) && p_idx == expected_idx) {
                uint32_t p4 = p3 + sz2;
                if (p4 < len && !is_target[p4] && buf[p4] == OP_drop) {
                    *sz_out = (p4 + 1) - pos;
                    return true;
                }
            }
        }
    }
    return false;
}

static inline bool qjs_jit_decode_push_const(const uint8_t *buf, uint32_t pos, int32_t *idx_out, uint32_t *sz_out)
{
    uint8_t op = buf[pos];
    if (op == OP_push_const8) {
        *idx_out = buf[pos + 1];
        *sz_out = 2;
        return true;
    }
    if (op == OP_push_const) {
        *idx_out = (int32_t)get_u32(buf + pos + 1);
        *sz_out = 5;
        return true;
    }
    return false;
}

static inline bool qjs_jit_decode_goto_back(const uint8_t *buf, uint32_t pos, int32_t *target_out, uint32_t *sz_out)
{
    uint8_t op = buf[pos];
    int32_t diff = 0;
    if (op == OP_goto8) {
        diff = (int8_t)buf[pos + 1]; *sz_out = 2;
    } else if (op == OP_goto16) {
        diff = (int16_t)get_u16(buf + pos + 1); *sz_out = 3;
    } else if (op == OP_goto) {
        diff = (int32_t)get_u32(buf + pos + 1); *sz_out = 5;
    } else {
        return false;
    }
    if (diff >= 0)
        return false;
    *target_out = (int32_t)(pos + 1) + diff;
    return true;
}

static bool qjs_jit_try_match_unboxed_loop(JSRuntime *rt, JSFunctionBytecode *b,
                                           uint32_t pos, uint32_t len,
                                           const uint8_t *is_target, QjsInsnPlan *out)
{
    const uint8_t *buf = b->byte_code_buf;
    uint32_t p = pos, sz = 0;
    int32_t i_idx = 0;
    if (!qjs_jit_decode_get_loc_any(buf, p, &i_idx, &sz))
        return false;
    p += sz;
    if (p >= len || is_target[p])
        return false;

    /* Check TypedArray length header vs scalar limit header */
    bool is_len_hdr = false;
    int32_t arr_idx = 0, lim_val = 0;
    uint32_t arr_is_arg = 0, lim_kind = 0;

    if (qjs_jit_decode_get_loc_any(buf, p, &lim_val, &sz)) {
        lim_kind = 0; p += sz;
    } else if (qjs_jit_decode_get_arg(buf, p, &lim_val, &sz)) {
        lim_kind = 1; p += sz;
    } else if (qjs_jit_decode_push_i32(buf, p, &lim_val, &sz)) {
        lim_kind = 2; p += sz;
    } else {
        return false;
    }
    if (p >= len || is_target[p])
        return false;

    if (buf[p] == OP_get_length && lim_kind <= 1) {
        is_len_hdr = true;
        arr_idx = lim_val;
        arr_is_arg = lim_kind;
        p += 1;
        if (p >= len || is_target[p])
            return false;
    }

    if (buf[p] != OP_lt)
        return false;
    p += 1;
    if (p >= len || is_target[p])
        return false;

    bool is_true = false;
    int32_t exit_pc = -1;
    if (!qjs_jit_decode_if_branch(buf, p, &is_true, &exit_pc, &sz) || is_true)
        return false;
    p += sz;
    if (p >= len || is_target[p] || exit_pc <= (int32_t)p || exit_pc > (int32_t)len)
        return false;

    /* Helper macro to ensure no internal branch targets inside loop body */
    #define STEP_CHECK(n) do { p += (n); if (p >= len || is_target[p]) return false; } while (0)

    if (is_len_hdr) {
        /* Body: get_loc_any(s), get_loc_any/arg(a), get_loc_any(i), get_array_el, add, [push_0, or], store_loc_any(s), inc_loc_any(i), goto_back(pos) */
        int32_t s_idx = 0, a2 = 0, i2 = 0, s2 = 0;
        if (!qjs_jit_decode_get_loc_any(buf, p, &s_idx, &sz) || s_idx == i_idx)
            return false;
        if (arr_is_arg == 0 && (arr_idx == i_idx || arr_idx == s_idx))
            return false;
        STEP_CHECK(sz);

        if (arr_is_arg == 0) {
            if (!qjs_jit_decode_get_loc_any(buf, p, &a2, &sz) || a2 != arr_idx)
                return false;
        } else {
            if (!qjs_jit_decode_get_arg(buf, p, &a2, &sz) || a2 != arr_idx)
                return false;
        }
        STEP_CHECK(sz);

        if (!qjs_jit_decode_get_loc_any(buf, p, &i2, &sz) || i2 != i_idx)
            return false;
        STEP_CHECK(sz);

        if (buf[p] != OP_get_array_el)
            return false;
        STEP_CHECK(1);

        /* Check 2-array dot product: get_loc/arg(b), get_loc(i), get_array_el, mul, add, store_loc(s), inc_loc(i), goto_back(pos) */
        if (buf[p] != OP_add) {
            int32_t b_idx = 0, i3 = 0;
            uint32_t b_is_arg = 0;
            if (qjs_jit_decode_get_loc_any(buf, p, &b_idx, &sz)) {
                b_is_arg = 0;
                if (b_idx == i_idx || b_idx == s_idx)
                    return false;
            } else if (qjs_jit_decode_get_arg(buf, p, &b_idx, &sz)) {
                b_is_arg = 1;
            } else {
                return false;
            }
            STEP_CHECK(sz);
            if (!qjs_jit_decode_get_loc_any(buf, p, &i3, &sz) || i3 != i_idx)
                return false;
            STEP_CHECK(sz);
            if (buf[p] != OP_get_array_el)
                return false;
            STEP_CHECK(1);
            if (buf[p] != OP_mul)
                return false;
            STEP_CHECK(1);
            if (buf[p] != OP_add)
                return false;
            STEP_CHECK(1);
            if (!qjs_jit_decode_store_loc_any(buf, p, len, is_target, &s2, &sz) || s2 != s_idx)
                return false;
            STEP_CHECK(sz);
            if (!qjs_jit_decode_inc_loc_any(buf, p, len, is_target, i_idx, &sz))
                return false;
            STEP_CHECK(sz);
            int32_t back_t = -1;
            if (!qjs_jit_decode_goto_back(buf, p, &back_t, &sz) || back_t != (int32_t)pos)
                return false;
            if ((int32_t)(p + sz) != exit_pc)
                return false;
            memset(out, 0, sizeof(*out));
            out->pc_off = pos;
            out->next_pc_off = pos;
            out->target_pc = exit_pc;
            out->desc = &desc_stencil_loop_ta_dot;
            out->imm32_0 = (int32_t)(((uint32_t)i_idx & 0xffffu) | (((uint32_t)s_idx & 0xffffu) << 16));
            out->imm32_1 = (int32_t)(((uint32_t)arr_idx & 0xffffu) | (arr_is_arg << 16));
            out->imm64_0 = (uint64_t)(uintptr_t)&rt->interrupt_handler;
            out->imm64_1 = ((uint64_t)((uint32_t)b_idx & 0xffffu)) | ((uint64_t)b_is_arg << 16);
            return true;
        }
        STEP_CHECK(1);

        bool is_i32_or0 = false;
        if (buf[p] == OP_push_0) {
            STEP_CHECK(1);
            if (buf[p] != OP_or)
                return false;
            is_i32_or0 = true;
            STEP_CHECK(1);
        }

        if (!qjs_jit_decode_store_loc_any(buf, p, len, is_target, &s2, &sz) || s2 != s_idx)
            return false;
        STEP_CHECK(sz);

        if (!qjs_jit_decode_inc_loc_any(buf, p, len, is_target, i_idx, &sz))
            return false;
        STEP_CHECK(sz);

        int32_t back_t = -1;
        if (!qjs_jit_decode_goto_back(buf, p, &back_t, &sz) || back_t != (int32_t)pos)
            return false;
        if ((int32_t)(p + sz) != exit_pc)
            return false;

        memset(out, 0, sizeof(*out));
        out->pc_off = pos;
        out->next_pc_off = pos;
        out->target_pc = exit_pc;
        out->desc = is_i32_or0 ? &desc_stencil_loop_ta_i32_sum : &desc_stencil_loop_ta_f64_sum;
        out->imm32_0 = (int32_t)(((uint32_t)i_idx & 0xffffu) | (((uint32_t)s_idx & 0xffffu) << 16));
        out->imm32_1 = (int32_t)(((uint32_t)arr_idx & 0xffffu) | (arr_is_arg << 16));
        out->imm64_0 = (uint64_t)(uintptr_t)&rt->interrupt_handler;
        return true;
    }

    /* Scalar limit header: check Sub-pattern A (f64_fma) and Sub-pattern B (add_i) */
    uint32_t body_start = p;

    /* Sub-pattern A: get_loc_any(s), push_const(c1), mul, push_const(c2), add, store_loc_any(s), inc_loc_any(i), goto_back(pos) */
    {
        p = body_start;
        int32_t s_idx = 0, c1_idx = 0, c2_idx = 0, s2 = 0;
        if (qjs_jit_decode_get_loc_any(buf, p, &s_idx, &sz) && s_idx != i_idx &&
            !(lim_kind == 0 && (lim_val == i_idx || lim_val == s_idx))) {
            p += sz;
            if (p < len && !is_target[p] && qjs_jit_decode_push_const(buf, p, &c1_idx, &sz) && c1_idx <= 0xffff) {
                p += sz;
                if (p < len && !is_target[p] && buf[p] == OP_mul) {
                    p += 1;
                    if (p < len && !is_target[p] && qjs_jit_decode_push_const(buf, p, &c2_idx, &sz) && c2_idx <= 0xffff) {
                        p += sz;
                        if (p < len && !is_target[p] && buf[p] == OP_add) {
                            p += 1;
                            if (p < len && !is_target[p] && qjs_jit_decode_store_loc_any(buf, p, len, is_target, &s2, &sz) && s2 == s_idx) {
                                p += sz;
                                if (p < len && !is_target[p] && qjs_jit_decode_inc_loc_any(buf, p, len, is_target, i_idx, &sz)) {
                                    p += sz;
                                    int32_t back_t = -1;
                                    if (p < len && !is_target[p] && qjs_jit_decode_goto_back(buf, p, &back_t, &sz) &&
                                        back_t == (int32_t)pos && (int32_t)(p + sz) == exit_pc) {
                                        memset(out, 0, sizeof(*out));
                                        out->pc_off = pos;
                                        out->next_pc_off = pos;
                                        out->target_pc = exit_pc;
                                        out->desc = &desc_stencil_loop_f64_fma;
                                        out->imm32_0 = (int32_t)(((uint32_t)i_idx & 0xffffu) | (((uint32_t)s_idx & 0xffffu) << 16));
                                        out->imm32_1 = (int32_t)(((uint32_t)c1_idx & 0xffffu) | (((uint32_t)c2_idx & 0xffffu) << 16));
                                        out->imm64_0 = (uint64_t)(uintptr_t)&rt->interrupt_handler;
                                        out->imm64_1 = ((uint64_t)(uint32_t)lim_val) | ((uint64_t)lim_kind << 32);
                                        return true;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    /* Sub-pattern B: (get_loc_any(i), add_loc(s)) OR (get_loc_any(s), get_loc_any(i), add, store_loc_any(s)) OR (get_loc0_loc1, add, store_loc_any(0)) */
    {
        p = body_start;
        int32_t s_idx = -1, v1 = 0, v2 = 0, s2 = 0;
        if (buf[p] == OP_get_loc0_loc1 && i_idx == 1) {
            p += 1;
            if (p < len && !is_target[p] && buf[p] == OP_add) {
                p += 1;
                if (p < len && !is_target[p] && qjs_jit_decode_store_loc_any(buf, p, len, is_target, &s2, &sz) && s2 == 0) {
                    s_idx = 0;
                    p += sz;
                }
            }
        } else if (qjs_jit_decode_get_loc_any(buf, p, &v1, &sz)) {
            p += sz;
            if (p < len && !is_target[p]) {
                if (v1 == i_idx && buf[p] == OP_add_loc) {
                    s_idx = (int32_t)buf[p + 1];
                    p += 2;
                } else if (v1 != i_idx && qjs_jit_decode_get_loc_any(buf, p, &v2, &sz) && v2 == i_idx) {
                    p += sz;
                    if (p < len && !is_target[p] && buf[p] == OP_add) {
                        p += 1;
                        if (p < len && !is_target[p] && qjs_jit_decode_store_loc_any(buf, p, len, is_target, &s2, &sz) && s2 == v1) {
                            s_idx = v1;
                            p += sz;
                        }
                    }
                }
            }
        }
        if (s_idx >= 0 && s_idx != i_idx && !(lim_kind == 0 && (lim_val == i_idx || lim_val == s_idx))) {
            if (p < len && !is_target[p] && qjs_jit_decode_inc_loc_any(buf, p, len, is_target, i_idx, &sz)) {
                p += sz;
                int32_t back_t = -1;
                if (p < len && !is_target[p] && qjs_jit_decode_goto_back(buf, p, &back_t, &sz) &&
                    back_t == (int32_t)pos && (int32_t)(p + sz) == exit_pc) {
                    memset(out, 0, sizeof(*out));
                    out->pc_off = pos;
                    out->next_pc_off = pos;
                    out->target_pc = exit_pc;
                    out->desc = &desc_stencil_loop_add_i;
                    out->imm32_0 = (int32_t)(((uint32_t)i_idx & 0xffffu) | (((uint32_t)s_idx & 0xffffu) << 16));
                    out->imm32_1 = lim_val;
                    out->imm64_0 = (uint64_t)(uintptr_t)&rt->interrupt_handler;
                    out->imm64_1 = (uint64_t)lim_kind;
                    return true;
                }
            }
        }
    }

    #undef STEP_CHECK
    return false;
}

static void qjs_jit_compile_func(JSRuntime *rt, JSFunctionBytecode *b)
{
    if (!rt->jit_enabled || b->jit_entry || b->jit_failed)
        return;
    if (b->func_kind != JS_FUNC_NORMAL || !b->byte_code_buf ||
        b->byte_code_len <= 0 || b->byte_code_len > 16384) {
        b->jit_failed = 1;
        return;
    }
    if (!qjs_jit_ensure_trampoline(rt)) {
        b->jit_failed = 1;
        return;
    }
    if (!b->ic_init_done && rt->ic_enabled)
        qjs_init_ic_table(rt, b);

    uint64_t t0 = qjs_jit_now_ns();
    int len = b->byte_code_len;
    const uint8_t *buf = b->byte_code_buf;

    /* Count instructions, build branch-target bitmap, and check rloc0/rloc1 eligibility */
    uint8_t *is_target = js_mallocz_rt(rt, (size_t)len);
    if (!is_target) {
        b->jit_failed = 1;
        return;
    }
    bool use_rloc0 = (b->var_count >= 1);
    bool use_rloc1 = (b->var_count >= 2);
    int n_insns = 0, pos = 0;
    while (pos < len) {
        uint8_t op = buf[pos];
        int sz = short_opcode_info(op).size;
        if (sz <= 0 || pos + sz > len) {
            js_free_rt(rt, is_target);
            b->jit_failed = 1;
            return;
        }
        int32_t tpc = -1;
        switch (op) {
        case OP_if_false8: case OP_if_true8: case OP_goto8:
            tpc = (pos + 1) + (int8_t)buf[pos + 1]; break;
        case OP_goto16:
            tpc = (pos + 1) + (int16_t)get_u16(buf + pos + 1); break;
        case OP_if_false: case OP_if_true: case OP_goto:
        case OP_catch: case OP_gosub:
            tpc = (pos + 1) + (int32_t)get_u32(buf + pos + 1); break;
        case OP_with_get_var: case OP_with_put_var: case OP_with_delete_var:
        case OP_with_make_ref: case OP_with_get_ref: case OP_with_get_ref_undef:
            tpc = (pos + 5) + (int32_t)get_u32(buf + pos + 5);
            use_rloc0 = false; use_rloc1 = false;
            break;
        case OP_eval: case OP_apply_eval: case OP_make_loc_ref:
        case OP_fclosure: case OP_fclosure8:
            use_rloc0 = false; use_rloc1 = false;
            break;
        case OP_set_loc_uninitialized: case OP_get_loc_check:
        case OP_put_loc_check: case OP_put_loc_check_init: {
            uint16_t li = get_u16(buf + pos + 1);
            if (li == 0) use_rloc0 = false;
            if (li == 1) use_rloc1 = false;
            break;
        }
        case OP_add_loc: {
            uint8_t li = buf[pos + 1];
            if (li == 0) use_rloc0 = false;
            if (li == 1) use_rloc1 = false;
            break;
        }
        default:
            break;
        }
        if (tpc >= 0 && tpc < len)
            is_target[tpc] = 1;
        n_insns++;
        pos += sz;
    }
    /* If any unboxed hot loop matches, skip rloc0/rloc1 (unboxed loop already keeps vars in native regs) */
    if (use_rloc0 || use_rloc1) {
        QjsInsnPlan dummy_ul;
        for (int p = 0; p < len; p++) {
            if (is_target[p] && qjs_jit_try_match_unboxed_loop(rt, b, (uint32_t)p, (uint32_t)len, is_target, &dummy_ul)) {
                use_rloc0 = false;
                use_rloc1 = false;
                break;
            }
        }
    }
    if (n_insns == 0) {
        js_free_rt(rt, is_target);
        b->jit_failed = 1;
        return;
    }

    /* Up to 3x n_insns to accommodate inserted tos_flush transitions & unboxed loop guards */
    QjsInsnPlan *plans = js_malloc_rt(rt, sizeof(QjsInsnPlan) * (size_t)(n_insns * 3 + 1));
    uint32_t *pc_to_off = js_malloc_rt(rt, sizeof(uint32_t) * (size_t)len);
    if (!plans || !pc_to_off) {
        js_free_rt(rt, is_target);
        js_free_rt(rt, plans);
        js_free_rt(rt, pc_to_off);
        b->jit_failed = 1;
        return;
    }
    memset(pc_to_off, 0xff, sizeof(uint32_t) * (size_t)len);

    /* Pass 1: select stencils (peephole fusion + TOS caching + rloc0/rloc1 + 1-pass type specialization) */
    enum { QJS_TY_ANY = 0, QJS_TY_INT = 1, QJS_TY_BOOL = 2 };
    int n_plans = 0;
    int tos = 0;
    uint8_t tos_type = QJS_TY_ANY;
    uint8_t loc_type[16];
    memset(loc_type, 0, sizeof(loc_type));
    pos = 0;
    while (pos < len) {
        if (is_target[pos]) {
            if (tos == 1) {
                QjsInsnPlan *fl = &plans[n_plans++];
                memset(fl, 0, sizeof(*fl));
                fl->desc = &desc_stencil_tos_flush;
                fl->pc_off = 0xffffffffu;
                fl->target_pc = -1;
                tos = 0;
            }
            tos_type = QJS_TY_ANY;
            memset(loc_type, 0, sizeof(loc_type));
        }

        bool emitted_unboxed_loop = false;
        if (is_target[pos] && tos == 0) {
            QjsInsnPlan ul;
            if (qjs_jit_try_match_unboxed_loop(rt, b, (uint32_t)pos, (uint32_t)len, is_target, &ul)) {
                plans[n_plans++] = ul;
                emitted_unboxed_loop = true;
            }
        }

        QjsInsnPlan tmp;
        uint32_t step = qjs_jit_try_fuse(rt, b, (uint32_t)pos, (uint32_t)len, is_target, &tmp);
        if (step == 0) {
            step = (uint32_t)short_opcode_info(buf[pos]).size;
            qjs_jit_select_stencil(rt, b, (uint32_t)pos, step, &tmp);
        }
        if (emitted_unboxed_loop)
            tmp.pc_off = 0xffffffffu; /* keep pc_to_off[pos] pointing at the unboxed loop guard */

        uint8_t in_tos_type = (tos == 1) ? tos_type : QJS_TY_ANY;
        if (tos == 1) {
            const QjsStencilDesc *u1 = qjs_jit_tos_s1_to_s1(tmp.desc);
            if (u1) {
                tmp.desc = u1;
            } else {
                const QjsStencilDesc *u0 = qjs_jit_tos_s1_to_s0(tmp.desc);
                if (u0) {
                    tmp.desc = u0;
                    tos = 0;
                } else {
                    /* Flush TOS to memory before running S0-only stencil */
                    QjsInsnPlan *fl = &plans[n_plans++];
                    memset(fl, 0, sizeof(*fl));
                    fl->desc = &desc_stencil_tos_flush;
                    fl->pc_off = 0xffffffffu;
                    fl->target_pc = -1;
                    tos = 0;
                    in_tos_type = QJS_TY_ANY;
                    /* Now in S0: check if tmp can produce TOS */
                    if (pos + (int)step < len) {
                        const QjsStencilDesc *up = qjs_jit_tos_s0_to_s1(tmp.desc);
                        if (up) {
                            tmp.desc = up;
                            tos = 1;
                        }
                    }
                }
            }
        } else {
            if (pos + (int)step < len) {
                const QjsStencilDesc *up = qjs_jit_tos_s0_to_s1(tmp.desc);
                if (up) {
                    tmp.desc = up;
                    tos = 1;
                }
            }
        }

        /* Apply Hot-Local Register Caching (rloc0/rloc1) & 1-Pass Type-Specialized Stencils */
        uint8_t next_tos_type = QJS_TY_ANY;
        const QjsStencilDesc *d = tmp.desc;
        if (d == &desc_stencil_get_loc_tos) {
            uint32_t li = (uint32_t)tmp.imm32_0;
            bool is_prim = (li < 16 && loc_type[li] != QJS_TY_ANY);
            if (li == 0 && use_rloc0)
                tmp.desc = is_prim ? &desc_stencil_get_rloc0_prim_tos : &desc_stencil_get_rloc0_tos;
            else if (li == 1 && use_rloc1)
                tmp.desc = is_prim ? &desc_stencil_get_rloc1_prim_tos : &desc_stencil_get_rloc1_tos;
            else if (is_prim)
                tmp.desc = &desc_stencil_get_loc_prim_tos;
            if (li < 16) next_tos_type = loc_type[li];
        } else if (d == &desc_stencil_put_loc_s1) {
            uint32_t li = (uint32_t)tmp.imm32_0;
            bool old_prim = (li < 16 && loc_type[li] != QJS_TY_ANY);
            if (li == 0 && use_rloc0)
                tmp.desc = old_prim ? &desc_stencil_put_rloc0_prim_tos : &desc_stencil_put_rloc0_tos;
            else if (li == 1 && use_rloc1)
                tmp.desc = old_prim ? &desc_stencil_put_rloc1_prim_tos : &desc_stencil_put_rloc1_tos;
            else if (old_prim)
                tmp.desc = &desc_stencil_put_loc_prim_tos;
            if (li < 16) loc_type[li] = in_tos_type;
        } else if (d == &desc_stencil_put_loc) {
            uint32_t li = (uint32_t)tmp.imm32_0;
            if (li == 0 && use_rloc0) tmp.desc = &desc_stencil_put_rloc0;
            else if (li == 1 && use_rloc1) tmp.desc = &desc_stencil_put_rloc1;
            if (li < 16) loc_type[li] = QJS_TY_ANY;
        } else if (d == &desc_stencil_set_loc_s1) {
            uint32_t li = (uint32_t)tmp.imm32_0;
            bool both_prim = (li < 16 && loc_type[li] != QJS_TY_ANY && in_tos_type != QJS_TY_ANY);
            if (li == 0 && use_rloc0)
                tmp.desc = both_prim ? &desc_stencil_set_rloc0_prim_tos : &desc_stencil_set_rloc0_tos;
            else if (li == 1 && use_rloc1)
                tmp.desc = both_prim ? &desc_stencil_set_rloc1_prim_tos : &desc_stencil_set_rloc1_tos;
            else if (both_prim)
                tmp.desc = &desc_stencil_set_loc_prim_tos;
            if (li < 16) loc_type[li] = in_tos_type;
            next_tos_type = in_tos_type;
        } else if (d == &desc_stencil_set_loc) {
            uint32_t li = (uint32_t)tmp.imm32_0;
            if (li == 0 && use_rloc0) tmp.desc = &desc_stencil_set_rloc0;
            else if (li == 1 && use_rloc1) tmp.desc = &desc_stencil_set_rloc1;
            if (li < 16) loc_type[li] = QJS_TY_ANY;
        } else if (d == &desc_stencil_inc_loc) {
            uint32_t li = (uint32_t)tmp.imm32_0;
            if (li == 0 && use_rloc0) tmp.desc = &desc_stencil_inc_rloc0;
            else if (li == 1 && use_rloc1) tmp.desc = &desc_stencil_inc_rloc1;
            if (li < 16) loc_type[li] = QJS_TY_ANY;
        } else if (d == &desc_stencil_dec_loc) {
            uint32_t li = (uint32_t)tmp.imm32_0;
            if (li == 0 && use_rloc0) tmp.desc = &desc_stencil_dec_rloc0;
            else if (li == 1 && use_rloc1) tmp.desc = &desc_stencil_dec_rloc1;
            if (li < 16) loc_type[li] = QJS_TY_ANY;
        } else if (d == &desc_stencil_get_loc_get_field_mono_tos) {
            uint32_t li = (uint32_t)tmp.imm32_0;
            if ((li == 0 && use_rloc0) || (li == 1 && use_rloc1)) {
                tmp.desc = (li == 0) ? &desc_stencil_get_rloc0_field_mono_tos
                                     : &desc_stencil_get_rloc1_field_mono_tos;
                tmp.imm32_0 = tmp.imm32_1;
                uint64_t sid = tmp.imm64_0;
                tmp.imm64_0 = tmp.imm64_1;
                tmp.imm64_1 = sid;
            }
        } else if (d == &desc_stencil_get_loc_push_i32_add_tos) {
            uint32_t li = (uint32_t)tmp.imm32_0;
            if (li == 0 && use_rloc0) tmp.desc = &desc_stencil_get_rloc0_i32_add_tos;
            else if (li == 1 && use_rloc1) tmp.desc = &desc_stencil_get_rloc1_i32_add_tos;
        } else if (d == &desc_stencil_if_false_s1 && (in_tos_type == QJS_TY_BOOL || in_tos_type == QJS_TY_INT)) {
            tmp.desc = &desc_stencil_if_false_i32_tos;
        } else if (d == &desc_stencil_if_true_s1 && (in_tos_type == QJS_TY_BOOL || in_tos_type == QJS_TY_INT)) {
            tmp.desc = &desc_stencil_if_true_i32_tos;
        } else if (in_tos_type == QJS_TY_INT) {
            if (d == &desc_stencil_add_s1) tmp.desc = &desc_stencil_add_rhs_i32_tos;
            else if (d == &desc_stencil_sub_s1) tmp.desc = &desc_stencil_sub_rhs_i32_tos;
            else if (d == &desc_stencil_and_s1) { tmp.desc = &desc_stencil_bit_and_rhs_i32_tos; next_tos_type = QJS_TY_INT; }
            else if (d == &desc_stencil_or_s1)  { tmp.desc = &desc_stencil_bit_or_rhs_i32_tos;  next_tos_type = QJS_TY_INT; }
            else if (d == &desc_stencil_xor_s1) { tmp.desc = &desc_stencil_bit_xor_rhs_i32_tos; next_tos_type = QJS_TY_INT; }
            else if (d == &desc_stencil_shl_s1) { tmp.desc = &desc_stencil_shl_rhs_i32_tos;     next_tos_type = QJS_TY_INT; }
            else if (d == &desc_stencil_sar_s1) { tmp.desc = &desc_stencil_sar_rhs_i32_tos;     next_tos_type = QJS_TY_INT; }
        }

        /* Track output TOS type for subsequent stencils in this basic block */
        if (tos == 1 && next_tos_type == QJS_TY_ANY) {
            if (d == &desc_stencil_push_i32_tos || d == &desc_stencil_push_i32_s1 ||
                d == &desc_stencil_and_s1 || d == &desc_stencil_or_s1 ||
                d == &desc_stencil_xor_s1 || d == &desc_stencil_shl_s1 ||
                d == &desc_stencil_sar_s1 || d == &desc_stencil_not_s1 ||
                d == &desc_stencil_push_i32_and_s1 || d == &desc_stencil_push_i32_or_s1) {
                next_tos_type = QJS_TY_INT;
            } else if (d == &desc_stencil_push_special_tos && tmp.imm32_1 == JS_TAG_BOOL) {
                next_tos_type = QJS_TY_BOOL;
            } else if (d == &desc_stencil_lnot_s1) {
                next_tos_type = QJS_TY_BOOL;
            }
        }
        /* Conservative invalidation for any other local-writing opcode */
        if (d == &desc_stencil_put_loc_check || d == &desc_stencil_put_loc_check_s1 ||
            d == &desc_stencil_set_loc_uninit || d == &desc_stencil_add_loc || d == &desc_stencil_add_loc_s1) {
            uint32_t li = (uint32_t)tmp.imm32_0;
            if (li < 16) loc_type[li] = QJS_TY_ANY;
        } else if (d == &desc_stencil_bailout) {
            memset(loc_type, 0, sizeof(loc_type));
        }
        tos_type = (tos == 1) ? next_tos_type : QJS_TY_ANY;

        plans[n_plans++] = tmp;
        pos += (int)step;
    }
    js_free_rt(rt, is_target);

    /* Pass 1.5: compute native offsets and pc_to_off map */
    uint32_t cur_off = 0;
    for (int i = 0; i < n_plans; i++) {
        QjsInsnPlan *pl = &plans[i];
        pl->native_off = cur_off;
        if (pl->pc_off != 0xffffffffu)
            pc_to_off[pl->pc_off] = cur_off;
        if (i + 1 < n_plans && pl->desc->fallthrough_size < pl->desc->size) {
            pl->emit_len = pl->desc->fallthrough_size;
        } else {
            pl->emit_len = pl->desc->size;
        }
        cur_off += pl->emit_len;
    }

    /* Validate all branch targets & check fast-call / leaf-call eligibility */
    bool can_fast_call = (b->func_kind == JS_FUNC_NORMAL &&
                          b->var_ref_count == 0 &&
                          (b->var_count + b->stack_size) <= 32);
    bool can_leaf_call = (can_fast_call && b->var_count <= 2 && (b->var_count + b->stack_size) <= 8);
    bool needs_obj_this = false;
    for (int i = 0; i < n_plans; i++) {
        const QjsStencilDesc *d = plans[i].desc;
        if (plans[i].target_pc >= 0) {
            if (plans[i].target_pc >= len || pc_to_off[plans[i].target_pc] == 0xffffffffu) {
                js_free_rt(rt, plans);
                js_free_rt(rt, pc_to_off);
                b->jit_failed = 1;
                return;
            }
        }
        if (can_fast_call) {
            if (d == &desc_stencil_bailout ||
                d == &desc_stencil_neg || d == &desc_stencil_neg_s1 ||
                d == &desc_stencil_not || d == &desc_stencil_not_s1 ||
                d == &desc_stencil_inc || d == &desc_stencil_inc_s1 ||
                d == &desc_stencil_dec || d == &desc_stencil_dec_s1 ||
                d == &desc_stencil_post_inc || d == &desc_stencil_post_dec) {
                can_fast_call = false;
                can_leaf_call = false;
            } else if (d == &desc_stencil_push_this || d == &desc_stencil_push_this_tos ||
                       d == &desc_stencil_push_this_get_field || d == &desc_stencil_push_this_get_field_tos ||
                       d == &desc_stencil_push_this_get_field_s1 || d == &desc_stencil_push_this_get_field2 ||
                       d == &desc_stencil_push_this_get_field_mono || d == &desc_stencil_push_this_get_field_mono_tos ||
                       d == &desc_stencil_push_this_get_field_mono_s1) {
                needs_obj_this = true;
            }
        }
        if (can_leaf_call) {
            if (d == &desc_stencil_call || d == &desc_stencil_call_tos ||
                d == &desc_stencil_call_method || d == &desc_stencil_call_method_tos ||
                d == &desc_stencil_tail_call || d == &desc_stencil_tail_call_method ||
                d == &desc_stencil_call_constructor || d == &desc_stencil_goto_back ||
                d == &desc_stencil_get_var_ref || d == &desc_stencil_get_var_ref_tos ||
                d == &desc_stencil_put_var_ref || d == &desc_stencil_put_var_ref_s1 ||
                d == &desc_stencil_set_var_ref || d == &desc_stencil_fclosure ||
                d == &desc_stencil_special_object || d == &desc_stencil_get_var ||
                d == &desc_stencil_put_var || d == &desc_stencil_object ||
                d == &desc_stencil_array_from || d == &desc_stencil_define_field ||
                d == &desc_stencil_define_field_s1 || d == &desc_stencil_regexp) {
                can_leaf_call = false;
            }
        }
    }

    /* Allocate from W^X slab (skip dedicated trampoline slab) */
    size_t alloc_len = (cur_off + 15u) & ~15u;
    QjsJitSlab *slab = rt->jit_slabs;
    while (slab && (slab->is_trampoline || slab->used + alloc_len > slab->size))
        slab = slab->next;
    if (!slab) {
        slab = qjs_jit_alloc_slab(rt, alloc_len);
        if (!slab) {
            js_free_rt(rt, plans);
            js_free_rt(rt, pc_to_off);
            b->jit_failed = 1;
            return;
        }
    }
    if (!qjs_jit_make_writable(slab)) {
        js_free_rt(rt, plans);
        js_free_rt(rt, pc_to_off);
        b->jit_failed = 1;
        return;
    }

    uint8_t *base = slab->mem + slab->used;
    slab->used += alloc_len;

    /* Pass 2: memcpy stencils and patch relocations */
    for (int i = 0; i < n_plans; i++) {
        QjsInsnPlan *pl = &plans[i];
        const QjsStencilDesc *d = pl->desc;
        uint8_t *dst = base + pl->native_off;
        memcpy(dst, d->code, pl->emit_len);

        uint8_t *next_addr = (i + 1 < n_plans) ? (base + plans[i + 1].native_off) : dst;
        uint8_t *target_addr = (pl->target_pc >= 0) ? (base + pc_to_off[pl->target_pc]) : dst;

        for (uint8_t j = 0; j < d->patch_count; j++) {
            const QjsStencilPatch *pt = &d->patches[j];
            if (pt->offset >= pl->emit_len)
                continue; /* stripped trailing jmp _QJS_NEXT */
            uint8_t *patch_loc = dst + pt->offset;
            uint64_t val = 0;
            switch (pt->kind) {
            case QJS_PATCH_NEXT:     val = (uint64_t)(uintptr_t)next_addr; break;
            case QJS_PATCH_TARGET:   val = (uint64_t)(uintptr_t)target_addr; break;
            case QJS_PATCH_IMM32_0:  val = (uint64_t)(uint32_t)pl->imm32_0; break;
            case QJS_PATCH_IMM32_1:  val = (uint64_t)(uint32_t)pl->imm32_1; break;
            case QJS_PATCH_IMM64_0:  val = pl->imm64_0; break;
            case QJS_PATCH_IMM64_1:  val = pl->imm64_1; break;
            case QJS_PATCH_HELPER_0: val = (uint64_t)(uintptr_t)pl->helper_0; break;
            case QJS_PATCH_HELPER_1: val = (uint64_t)(uintptr_t)pl->helper_1; break;
            }
            if (pt->reloc_type == QJS_RELOC_PC32) {
                int64_t rel = (int64_t)val - (int64_t)(uintptr_t)patch_loc + (int64_t)pt->addend;
                int32_t rel32 = (int32_t)rel;
                memcpy(patch_loc, &rel32, 4);
            } else if (pt->reloc_type == QJS_RELOC_ABS32) {
                uint32_t v32 = (uint32_t)(val + (uint64_t)(int64_t)pt->addend);
                memcpy(patch_loc, &v32, 4);
            } else if (pt->reloc_type == QJS_RELOC_ABS64) {
                uint64_t v64 = val + (uint64_t)(int64_t)pt->addend;
                memcpy(patch_loc, &v64, 8);
            } else if (pt->reloc_type == QJS_RELOC_AARCH64_JUMP26) {
                int64_t rel = ((int64_t)val - (int64_t)(uintptr_t)patch_loc + (int64_t)pt->addend) >> 2;
                uint32_t insn;
                memcpy(&insn, patch_loc, 4);
                insn = (insn & 0xfc000000u) | ((uint32_t)rel & 0x03ffffffu);
                memcpy(patch_loc, &insn, 4);
            } else if (pt->reloc_type >= QJS_RELOC_AARCH64_MOVW_G0 &&
                       pt->reloc_type <= QJS_RELOC_AARCH64_MOVW_G3) {
                unsigned shift = (unsigned)(pt->reloc_type - QJS_RELOC_AARCH64_MOVW_G0) * 16u;
                uint64_t v64 = val + (uint64_t)(int64_t)pt->addend;
                uint32_t imm16 = (uint32_t)((v64 >> shift) & 0xffffu);
                uint32_t insn;
                memcpy(&insn, patch_loc, 4);
                insn = (insn & ~(0xffffu << 5)) | (imm16 << 5);
                memcpy(patch_loc, &insn, 4);
            }
        }
    }

    if (!qjs_jit_make_executable(slab, base, cur_off)) {
        js_free_rt(rt, plans);
        js_free_rt(rt, pc_to_off);
        b->jit_failed = 1;
        return;
    }

    slab->live_funcs++;
    slab->code_bytes += cur_off;

    b->jit_entry = base;
    b->jit_pc_to_off = pc_to_off;
    b->jit_flags = 0;
    if (can_fast_call) {
        b->jit_flags |= QJS_JIT_FLAG_FAST_CALL;
        if (can_leaf_call)
            b->jit_flags |= QJS_JIT_FLAG_LEAF_CALL;
        if (needs_obj_this)
            b->jit_flags |= QJS_JIT_FLAG_NEEDS_OBJ_THIS;
    }
    js_free_rt(rt, plans);

    rt->jit_compiled_funcs++;
    rt->jit_code_bytes += cur_off;
    rt->jit_compile_ns += (qjs_jit_now_ns() - t0);
}

static inline int64_t qjs_jit_enter(JSRuntime *rt, void *entry, JSContext *ctx,
                                    JSStackFrame *sf, JSValue *sp,
                                    JSValue *var_buf, JSValue *arg_buf, JSValue *cpool)
{
    QjsJitTrampolineFn tramp = (QjsJitTrampolineFn)rt->jit_trampoline;
    JSValue rloc0 = (sp > var_buf) ? var_buf[0] : 0;
    JSValue rloc1 = (sp > var_buf + 1) ? var_buf[1] : 0;
    return tramp(entry, ctx, sf, sp, var_buf, arg_buf, cpool, rloc0, rloc1);
}

#endif /* (__linux__ || __APPLE__) && (__x86_64__ || __aarch64__) */
#endif /* QJS_JIT_H */
