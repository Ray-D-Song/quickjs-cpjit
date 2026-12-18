/*
 * Lightweight Native RegExp JIT & Prefix Accelerator for QuickJS libregexp
 * Targets: x86_64 (Linux/macOS) & ARM64 (macOS Apple Silicon / Linux AArch64)
 *
 * Layer 1: Anchor / literal-prefix (memchr/memcmp) / 256-bit first-byte bitmap scan
 * Layer 2: Single-pass native x86_64 & ARM64 backtracking JIT with 256-bit range bitmaps
 * Falls back transparently to lre_exec_backtrack for Unicode/16-bit/backrefs/lookarounds/overflow.
 */
#ifndef LRE_JIT_H
#define LRE_JIT_H

#if (defined(__linux__) || defined(__APPLE__)) && (defined(__x86_64__) || defined(__aarch64__))

#include <sys/mman.h>
#if defined(__APPLE__) && defined(__aarch64__)
#include <pthread.h>
#include <libkern/OSCacheControl.h>
#endif
#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif

typedef struct LreJitCtx {
    const uint8_t *cbuf;
    const uint8_t *cend;
    uint8_t **capture;
    uint64_t *bt_base;
    uint64_t *bt_limit;
} LreJitCtx;

/* Returns: 1 = match, 0 = no match, -1 = fallback to interpreter */
typedef int (*LreJitMatchFn)(const uint8_t *cptr, LreJitCtx *jctx);

#define LRE_JIT_MAX_PREFIX 16
#define LRE_JIT_CACHE_SIZE 256
#define LRE_JIT_MAX_BC     4096
#define LRE_JIT_MAX_BMS    128

enum {
    LRE_ACCEL_NONE = 0,
    LRE_ACCEL_ANCHOR_START,   /* ^ without multiline */
    LRE_ACCEL_ANCHOR_START_M, /* ^ with multiline */
    LRE_ACCEL_EXACT_LITERAL,  /* entire pattern is ASCII literal */
    LRE_ACCEL_PREFIX,         /* starts with >=1 exact ASCII bytes */
    LRE_ACCEL_FIRST_BM,       /* non-universal 256-bit first-byte bitmap */
};

typedef struct LreJitEntry {
    const uint8_t *bc_buf;
    uint32_t bc_len;
    uint16_t re_flags;
    uint8_t capture_count;
    uint8_t is_unanchored;
    uint64_t bc_hash;
    uint8_t accel_kind;
    uint8_t prefix_len;
    uint8_t prefix[LRE_JIT_MAX_PREFIX];
    uint8_t first_bm[32];
    uint8_t *code_mem;
    size_t code_size;
    LreJitMatchFn fn;
} LreJitEntry;

static LreJitEntry lre_jit_cache[LRE_JIT_CACHE_SIZE];
static int lre_jit_enabled_state = -1; /* -1 = uninit, 0 = off, 1 = on */

static inline bool lre_jit_is_enabled(void)
{
    if (unlikely(lre_jit_enabled_state < 0)) {
        const char *e = getenv("QJS_CPJIT");
        if (!e)
            e = getenv("LEXE_CPJIT");
        lre_jit_enabled_state = (!e || (e[0] != '0' && strcmp(e, "ic") != 0)) ? 1 : 0;
    }
    return lre_jit_enabled_state != 0;
}

static uint64_t lre_jit_hash_bc(const uint8_t *buf, uint32_t len)
{
    uint64_t h = 14695981039346656037ULL;
    for (uint32_t i = 0; i < len; i++) {
        h ^= buf[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static inline void lre_bm_set(uint8_t bm[32], uint8_t c)
{
    bm[c >> 3] |= (uint8_t)(1u << (c & 7));
}

static inline bool lre_bm_test(const uint8_t bm[32], uint8_t c)
{
    return (bm[c >> 3] & (1u << (c & 7))) != 0;
}

static void lre_bm_fill_range(uint8_t bm[32], const uint8_t *pc, bool ignore_case)
{
    int n = get_u16(pc);
    const uint8_t *pairs = pc + 2;
    memset(bm, 0, 32);
    for (int c = 0; c < 256; c++) {
        uint32_t ch = ignore_case ? (uint32_t)lre_canonicalize(c, false) : (uint32_t)c;
        for (int i = 0; i < n; i++) {
            uint32_t lo = get_u16(pairs + i * 4);
            uint32_t hi = get_u16(pairs + i * 4 + 2);
            if (ch >= lo && ch <= hi) {
                lre_bm_set(bm, (uint8_t)c);
                break;
            }
        }
    }
}

static void lre_bm_fill_space(uint8_t bm[32], bool invert)
{
    memset(bm, 0, 32);
    for (int c = 0; c < 256; c++) {
        bool sp = (c == ' ' || (c >= '\t' && c <= '\r') || c == 0xa0);
        if (sp ^ invert)
            lre_bm_set(bm, (uint8_t)c);
    }
}

static void lre_bm_fill_word(uint8_t bm[32])
{
    memset(bm, 0, 32);
    for (int c = 0; c < 256; c++) {
        if (lre_is_word_byte(c))
            lre_bm_set(bm, (uint8_t)c);
    }
}

static void lre_bm_fill_dot(uint8_t bm[32])
{
    memset(bm, 0xff, 32);
    bm['\n' >> 3] &= (uint8_t)~(1u << ('\n' & 7));
    bm['\r' >> 3] &= (uint8_t)~(1u << ('\r' & 7));
}

static bool lre_bm_is_full(const uint8_t bm[32])
{
    for (int i = 0; i < 32; i++) {
        if (bm[i] != 0xff)
            return false;
    }
    return true;
}

static bool lre_bm_is_empty(const uint8_t bm[32])
{
    for (int i = 0; i < 32; i++) {
        if (bm[i] != 0)
            return false;
    }
    return true;
}

/* Compute exact first-byte bitmap starting at `pos` inside `bc` (length `bc_len`).
   Returns false if pattern can match empty string or any byte (universal). */
static bool lre_compute_first_bm(const uint8_t *bc, uint32_t bc_len, uint32_t pos,
                                 uint8_t bm[32], int depth)
{
    if (depth > 12 || pos >= bc_len)
        return false;
    uint8_t op = bc[pos];
    switch (op) {
    case REOP_save_start:
    case REOP_save_end:
        return lre_compute_first_bm(bc, bc_len, pos + 2, bm, depth + 1);
    case REOP_save_reset:
        return lre_compute_first_bm(bc, bc_len, pos + 3, bm, depth + 1);
    case REOP_goto: {
        int32_t off = (int32_t)get_u32(bc + pos + 1);
        uint32_t tgt = pos + 5 + (uint32_t)off;
        if (tgt <= pos || tgt >= bc_len) return false;
        return lre_compute_first_bm(bc, bc_len, tgt, bm, depth + 1);
    }
    case REOP_split_goto_first:
    case REOP_split_next_first: {
        int32_t off = (int32_t)get_u32(bc + pos + 1);
        uint32_t tgt = pos + 5 + (uint32_t)off;
        if (tgt <= pos || tgt >= bc_len) return false;
        if (!lre_compute_first_bm(bc, bc_len, pos + 5, bm, depth + 1))
            return false;
        if (!lre_compute_first_bm(bc, bc_len, tgt, bm, depth + 1))
            return false;
        return true;
    }
    case REOP_word_boundary:
    case REOP_word_boundary_i:
    case REOP_not_word_boundary:
    case REOP_not_word_boundary_i:
        return lre_compute_first_bm(bc, bc_len, pos + 1, bm, depth + 1);
    case REOP_char: {
        uint16_t c = get_u16(bc + pos + 1);
        if (c >= 256) return false;
        lre_bm_set(bm, (uint8_t)c);
        return true;
    }
    case REOP_char_i: {
        uint16_t target = get_u16(bc + pos + 1);
        if (target >= 256) return false;
        for (int c = 0; c < 256; c++) {
            if ((uint32_t)lre_canonicalize(c, false) == target)
                lre_bm_set(bm, (uint8_t)c);
        }
        return true;
    }
    case REOP_range:
    case REOP_range_i: {
        uint8_t tmp[32];
        lre_bm_fill_range(tmp, bc + pos + 1, op == REOP_range_i);
        for (int i = 0; i < 32; i++) bm[i] |= tmp[i];
        return true;
    }
    case REOP_space:
    case REOP_not_space: {
        uint8_t tmp[32];
        lre_bm_fill_space(tmp, op == REOP_not_space);
        for (int i = 0; i < 32; i++) bm[i] |= tmp[i];
        return true;
    }
    case REOP_dot: {
        uint8_t tmp[32];
        lre_bm_fill_dot(tmp);
        for (int i = 0; i < 32; i++) bm[i] |= tmp[i];
        return true;
    }
    default:
        return false;
    }
}

/* ==================== Layer 2: Native Backtracking JIT Emitter ==================== */

typedef struct LreJitFixup {
    uint32_t code_off;
    uint32_t target_bc; /* 0xffffffffu = fail_label, 0xfffffffeu = overflow_label */
    uint8_t kind;       /* 0 = rel32/b26, 1 = abs64/adr64 (target addr), 2 = bm_ref */
} LreJitFixup;

#define LRE_FIXUP_FAIL     0xffffffffu
#define LRE_FIXUP_OVERFLOW 0xfffffffeu

typedef struct LreJitBuf {
    uint8_t code[32768];
    uint32_t len;
    uint8_t bms[LRE_JIT_MAX_BMS][32];
    uint32_t n_bms;
    LreJitFixup fixups[4096];
    uint32_t n_fixups;
    uint32_t bc_to_code[LRE_JIT_MAX_BC + 1];
    uint32_t fail_off;
    uint32_t overflow_off;
    bool err;
} LreJitBuf;

static int lre_jit_add_bm(LreJitBuf *b, const uint8_t bm[32])
{
    for (uint32_t i = 0; i < b->n_bms; i++) {
        if (memcmp(b->bms[i], bm, 32) == 0)
            return (int)i;
    }
    if (b->n_bms >= LRE_JIT_MAX_BMS) {
        b->err = true;
        return 0;
    }
    memcpy(b->bms[b->n_bms], bm, 32);
    return (int)(b->n_bms++);
}

static inline void lre_add_fixup(LreJitBuf *b, uint32_t code_off, uint32_t target_bc, uint8_t kind)
{
    if (b->n_fixups >= 4096) {
        b->err = true;
        return;
    }
    b->fixups[b->n_fixups].code_off = code_off;
    b->fixups[b->n_fixups].target_bc = target_bc;
    b->fixups[b->n_fixups].kind = kind;
    b->n_fixups++;
}

#if defined(__x86_64__)

static inline void e8(LreJitBuf *b, uint8_t v) {
    if (b->len + 1 > sizeof(b->code)) { b->err = true; return; }
    b->code[b->len++] = v;
}
static inline void e32(LreJitBuf *b, uint32_t v) {
    if (b->len + 4 > sizeof(b->code)) { b->err = true; return; }
    memcpy(b->code + b->len, &v, 4);
    b->len += 4;
}
static inline void e64(LreJitBuf *b, uint64_t v) {
    if (b->len + 8 > sizeof(b->code)) { b->err = true; return; }
    memcpy(b->code + b->len, &v, 8);
    b->len += 8;
}

/* x86_64 register allocation:
   rdi = cptr, r12 = cbuf, r13 = cend, r14 = capture, r15 = bt_sp, rbx = bt_limit, rbp = bt_base
   scratch: rax, rcx, rdx, r8, r9, r10, r11, rsi */

static void x64_jmp_rel32(LreJitBuf *b, uint32_t target_bc) {
    e8(b, 0xe9);
    lre_add_fixup(b, b->len, target_bc, 0);
    e32(b, 0);
}
static void x64_jcc_rel32(LreJitBuf *b, uint8_t cc, uint32_t target_bc) {
    e8(b, 0x0f); e8(b, cc);
    lre_add_fixup(b, b->len, target_bc, 0);
    e32(b, 0);
}
/* cmp rdi, r13; jae fail */
static void x64_check_end(LreJitBuf *b) {
    e8(b, 0x4c); e8(b, 0x39); e8(b, 0xef); /* cmp rdi, r13 */
    x64_jcc_rel32(b, 0x83, LRE_FIXUP_FAIL); /* jae fail */
}
/* Emit bitmap test on byte [rdi] (clobbers rax, rcx, rdx) */
static void x64_emit_bm_test(LreJitBuf *b, int bm_idx) {
    x64_check_end(b);
    /* movzx eax, byte [rdi] */
    e8(b, 0x0f); e8(b, 0xb6); e8(b, 0x07);
    /* lea rdx, [rip + disp32(bm_idx)] */
    e8(b, 0x48); e8(b, 0x8d); e8(b, 0x15);
    lre_add_fixup(b, b->len, (uint32_t)bm_idx, 2);
    e32(b, 0);
    /* bt [rdx], eax */
    e8(b, 0x0f); e8(b, 0xa3); e8(b, 0x02);
    /* jnc fail */
    x64_jcc_rel32(b, 0x83, LRE_FIXUP_FAIL);
    /* inc rdi */
    e8(b, 0x48); e8(b, 0xff); e8(b, 0xc7);
}
/* Push capture undo if r15 != rbp, then capture[idx] = val_reg (rax = val to store) */
static void x64_emit_save_cap(LreJitBuf *b, uint32_t cap_idx, bool set_null) {
    /* cmp r15, rbp; je skip_undo */
    e8(b, 0x49); e8(b, 0x39); e8(b, 0xef); /* cmp r15, rbp */
    e8(b, 0x74);
    uint32_t skip_j = b->len;
    e8(b, 0);
    /* cmp r15, rbx; jae overflow */
    e8(b, 0x49); e8(b, 0x39); e8(b, 0xdf);
    x64_jcc_rel32(b, 0x83, LRE_FIXUP_OVERFLOW);
    /* mov rax, ~(uint64_t)cap_idx (negative int64); mov [r15], rax */
    e8(b, 0x48); e8(b, 0xc7); e8(b, 0xc0); e32(b, (uint32_t)(-(int32_t)(cap_idx + 1u)));
    e8(b, 0x49); e8(b, 0x89); e8(b, 0x07); /* mov [r15], rax */
    /* mov rax, [r14 + cap_idx*8]; mov [r15+8], rax */
    e8(b, 0x49); e8(b, 0x8b); e8(b, 0x86); e32(b, cap_idx * 8u);
    e8(b, 0x49); e8(b, 0x89); e8(b, 0x47); e8(b, 8);
    /* add r15, 16 */
    e8(b, 0x49); e8(b, 0x83); e8(b, 0xc7); e8(b, 16);
    b->code[skip_j] = (uint8_t)(b->len - (skip_j + 1));
    if (set_null) {
        /* mov qword [r14 + cap_idx*8], 0 */
        e8(b, 0x49); e8(b, 0xc7); e8(b, 0x86); e32(b, cap_idx * 8u); e32(b, 0);
    } else {
        /* mov [r14 + cap_idx*8], rdi */
        e8(b, 0x49); e8(b, 0x89); e8(b, 0xbe); e32(b, cap_idx * 8u);
    }
}

static bool lre_jit_compile_arch(LreJitBuf *b, const uint8_t *bc, uint32_t bc_len,
                                 uint32_t start_pc, uint8_t capture_count, uint8_t reg_count,
                                 int word_bm_idx)
{
    /* Prologue: push rbx, rbp, r12, r13, r14, r15 */
    e8(b, 0x53); e8(b, 0x55);
    e8(b, 0x41); e8(b, 0x54);
    e8(b, 0x41); e8(b, 0x55);
    e8(b, 0x41); e8(b, 0x56);
    e8(b, 0x41); e8(b, 0x57);
    /* r12 = rsi->cbuf (0), r13 = rsi->cend (8), r14 = rsi->capture (16),
       r15 = rsi->bt_base (24), rbp = r15, rbx = rsi->bt_limit (32) */
    e8(b, 0x4c); e8(b, 0x8b); e8(b, 0x26);                   /* mov r12, [rsi] */
    e8(b, 0x4c); e8(b, 0x8b); e8(b, 0x6e); e8(b, 8);         /* mov r13, [rsi+8] */
    e8(b, 0x4c); e8(b, 0x8b); e8(b, 0x76); e8(b, 16);        /* mov r14, [rsi+16] */
    e8(b, 0x4c); e8(b, 0x8b); e8(b, 0x7e); e8(b, 24);        /* mov r15, [rsi+24] */
    e8(b, 0x4c); e8(b, 0x89); e8(b, 0xfd);                   /* mov rbp, r15 */
    e8(b, 0x48); e8(b, 0x8b); e8(b, 0x5e); e8(b, 32);        /* mov rbx, [rsi+32] */

    /* Emit body opcodes */
    uint32_t pos = start_pc;
    while (pos < bc_len && !b->err) {
        b->bc_to_code[pos] = b->len;
        uint8_t op = bc[pos];
        switch (op) {
        case REOP_match:
            /* mov eax, 1; epilogue */
            e8(b, 0xb8); e32(b, 1);
            e8(b, 0x41); e8(b, 0x5f); e8(b, 0x41); e8(b, 0x5e);
            e8(b, 0x41); e8(b, 0x5d); e8(b, 0x41); e8(b, 0x5c);
            e8(b, 0x5d); e8(b, 0x5b); e8(b, 0xc3);
            pos += 1;
            break;
        case REOP_char: {
            uint16_t c = get_u16(bc + pos + 1);
            if (c >= 256) return false;
            x64_check_end(b);
            /* cmp byte [rdi], c; jne fail; inc rdi */
            e8(b, 0x80); e8(b, 0x3f); e8(b, (uint8_t)c);
            x64_jcc_rel32(b, 0x85, LRE_FIXUP_FAIL);
            e8(b, 0x48); e8(b, 0xff); e8(b, 0xc7);
            pos += 3;
            break;
        }
        case REOP_char_i: {
            uint16_t target = get_u16(bc + pos + 1);
            if (target >= 256) return false;
            if (target >= 'A' && target <= 'Z') {
                x64_check_end(b);
                /* movzx eax, byte [rdi]; or al, 0x20; cmp al, target|0x20; jne fail; inc rdi */
                e8(b, 0x0f); e8(b, 0xb6); e8(b, 0x07);
                e8(b, 0x0c); e8(b, 0x20);
                e8(b, 0x3c); e8(b, (uint8_t)(target | 0x20));
                x64_jcc_rel32(b, 0x85, LRE_FIXUP_FAIL);
                e8(b, 0x48); e8(b, 0xff); e8(b, 0xc7);
            } else {
                uint8_t bm[32];
                memset(bm, 0, 32);
                for (int c = 0; c < 256; c++) {
                    if ((uint32_t)lre_canonicalize(c, false) == target)
                        lre_bm_set(bm, (uint8_t)c);
                }
                int idx = lre_jit_add_bm(b, bm);
                x64_emit_bm_test(b, idx);
            }
            pos += 3;
            break;
        }
        case REOP_any:
            x64_check_end(b);
            e8(b, 0x48); e8(b, 0xff); e8(b, 0xc7); /* inc rdi */
            pos += 1;
            break;
        case REOP_dot:
            x64_check_end(b);
            /* movzx eax, byte [rdi]; cmp al, '\n'; je fail; cmp al, '\r'; je fail; inc rdi */
            e8(b, 0x0f); e8(b, 0xb6); e8(b, 0x07);
            e8(b, 0x3c); e8(b, '\n');
            x64_jcc_rel32(b, 0x84, LRE_FIXUP_FAIL);
            e8(b, 0x3c); e8(b, '\r');
            x64_jcc_rel32(b, 0x84, LRE_FIXUP_FAIL);
            e8(b, 0x48); e8(b, 0xff); e8(b, 0xc7);
            pos += 1;
            break;
        case REOP_range:
        case REOP_range_i: {
            int n = get_u16(bc + pos + 1);
            uint8_t bm[32];
            lre_bm_fill_range(bm, bc + pos + 1, op == REOP_range_i);
            int idx = lre_jit_add_bm(b, bm);
            x64_emit_bm_test(b, idx);
            pos += (uint32_t)(3 + 4 * n);
            break;
        }
        case REOP_space:
        case REOP_not_space: {
            uint8_t bm[32];
            lre_bm_fill_space(bm, op == REOP_not_space);
            int idx = lre_jit_add_bm(b, bm);
            x64_emit_bm_test(b, idx);
            pos += 1;
            break;
        }
        case REOP_line_start:
            /* cmp rdi, r12; jne fail */
            e8(b, 0x4c); e8(b, 0x39); e8(b, 0xe7);
            x64_jcc_rel32(b, 0x85, LRE_FIXUP_FAIL);
            pos += 1;
            break;
        case REOP_line_start_m: {
            /* cmp rdi, r12; je ok; movzx eax, byte [rdi-1]; cmp al, '\n'; je ok; cmp al, '\r'; jne fail */
            e8(b, 0x4c); e8(b, 0x39); e8(b, 0xe7);
            e8(b, 0x74); uint32_t j1 = b->len; e8(b, 0);
            e8(b, 0x0f); e8(b, 0xb6); e8(b, 0x47); e8(b, 0xff);
            e8(b, 0x3c); e8(b, '\n');
            e8(b, 0x74); uint32_t j2 = b->len; e8(b, 0);
            e8(b, 0x3c); e8(b, '\r');
            x64_jcc_rel32(b, 0x85, LRE_FIXUP_FAIL);
            b->code[j1] = (uint8_t)(b->len - (j1 + 1));
            b->code[j2] = (uint8_t)(b->len - (j2 + 1));
            pos += 1;
            break;
        }
        case REOP_line_end:
            /* cmp rdi, r13; jne fail */
            e8(b, 0x4c); e8(b, 0x39); e8(b, 0xef);
            x64_jcc_rel32(b, 0x85, LRE_FIXUP_FAIL);
            pos += 1;
            break;
        case REOP_line_end_m: {
            /* cmp rdi, r13; je ok; movzx eax, byte [rdi]; cmp al, '\n'; je ok; cmp al, '\r'; jne fail */
            e8(b, 0x4c); e8(b, 0x39); e8(b, 0xef);
            e8(b, 0x74); uint32_t j1 = b->len; e8(b, 0);
            e8(b, 0x0f); e8(b, 0xb6); e8(b, 0x07);
            e8(b, 0x3c); e8(b, '\n');
            e8(b, 0x74); uint32_t j2 = b->len; e8(b, 0);
            e8(b, 0x3c); e8(b, '\r');
            x64_jcc_rel32(b, 0x85, LRE_FIXUP_FAIL);
            b->code[j1] = (uint8_t)(b->len - (j1 + 1));
            b->code[j2] = (uint8_t)(b->len - (j2 + 1));
            pos += 1;
            break;
        }
        case REOP_word_boundary:
        case REOP_word_boundary_i:
        case REOP_not_word_boundary:
        case REOP_not_word_boundary_i: {
            bool is_not = (op == REOP_not_word_boundary || op == REOP_not_word_boundary_i);
            /* lea rdx, [rip + word_bm] */
            e8(b, 0x48); e8(b, 0x8d); e8(b, 0x15);
            lre_add_fixup(b, b->len, (uint32_t)word_bm_idx, 2);
            e32(b, 0);
            /* xor ecx, ecx (v1=0); cmp rdi, r12; je skip1; movzx eax, [rdi-1]; bt [rdx], eax; setc cl */
            e8(b, 0x31); e8(b, 0xc9);
            e8(b, 0x4c); e8(b, 0x39); e8(b, 0xe7);
            e8(b, 0x74); uint32_t s1 = b->len; e8(b, 0);
            e8(b, 0x0f); e8(b, 0xb6); e8(b, 0x47); e8(b, 0xff);
            e8(b, 0x0f); e8(b, 0xa3); e8(b, 0x02);
            e8(b, 0x0f); e8(b, 0x92); e8(b, 0xc1);
            b->code[s1] = (uint8_t)(b->len - (s1 + 1));
            /* xor r8d, r8d (v2=0); cmp rdi, r13; jae skip2; movzx eax, [rdi]; bt [rdx], eax; setc r8b */
            e8(b, 0x45); e8(b, 0x31); e8(b, 0xc0);
            e8(b, 0x4c); e8(b, 0x39); e8(b, 0xef);
            e8(b, 0x73); uint32_t s2 = b->len; e8(b, 0);
            e8(b, 0x0f); e8(b, 0xb6); e8(b, 0x07);
            e8(b, 0x0f); e8(b, 0xa3); e8(b, 0x02);
            e8(b, 0x41); e8(b, 0x0f); e8(b, 0x92); e8(b, 0xc0);
            b->code[s2] = (uint8_t)(b->len - (s2 + 1));
            /* cmp cl, r8b; (je fail for \b, jne fail for \B) */
            e8(b, 0x44); e8(b, 0x38); e8(b, 0xc1);
            x64_jcc_rel32(b, is_not ? 0x85 : 0x84, LRE_FIXUP_FAIL);
            pos += 1;
            break;
        }
        case REOP_save_start:
        case REOP_save_end: {
            if (pos + 2 > bc_len || bc[pos + 1] >= capture_count) return false;
            uint32_t cap_idx = (uint32_t)bc[pos + 1] * 2u + (op == REOP_save_end ? 1u : 0u);
            x64_emit_save_cap(b, cap_idx, false);
            pos += 2;
            break;
        }
        case REOP_save_reset: {
            if (pos + 3 > bc_len) return false;
            uint32_t s_idx = bc[pos + 1];
            uint32_t e_idx = bc[pos + 2];
            if (e_idx >= capture_count || s_idx > e_idx) return false;
            for (uint32_t i = s_idx; i <= e_idx; i++) {
                x64_emit_save_cap(b, i * 2u, true);
                x64_emit_save_cap(b, i * 2u + 1u, true);
            }
            pos += 3;
            break;
        }
        case REOP_set_char_pos: {
            if (pos + 2 > bc_len || bc[pos + 1] >= reg_count) return false;
            uint32_t cap_idx = (uint32_t)capture_count * 2u + (uint32_t)bc[pos + 1];
            x64_emit_save_cap(b, cap_idx, false);
            pos += 2;
            break;
        }
        case REOP_check_advance: {
            if (pos + 2 > bc_len || bc[pos + 1] >= reg_count) return false;
            uint32_t cap_idx = (uint32_t)capture_count * 2u + (uint32_t)bc[pos + 1];
            /* cmp rdi, [r14 + cap_idx*8]; je fail */
            e8(b, 0x49); e8(b, 0x3b); e8(b, 0xbe); e32(b, cap_idx * 8u);
            x64_jcc_rel32(b, 0x84, LRE_FIXUP_FAIL);
            pos += 2;
            break;
        }
        case REOP_goto: {
            int32_t off = (int32_t)get_u32(bc + pos + 1);
            uint32_t tgt = pos + 5 + (uint32_t)off;
            if (tgt < start_pc || tgt >= bc_len) return false;
            x64_jmp_rel32(b, tgt);
            pos += 5;
            break;
        }
        case REOP_split_goto_first:
        case REOP_split_next_first: {
            int32_t off = (int32_t)get_u32(bc + pos + 1);
            uint32_t tgt = pos + 5 + (uint32_t)off;
            uint32_t next_pc = pos + 5;
            if (tgt < start_pc || tgt >= bc_len) return false;
            uint32_t push_bc = (op == REOP_split_goto_first) ? next_pc : tgt;
            /* cmp r15, rbx; jae overflow */
            e8(b, 0x49); e8(b, 0x39); e8(b, 0xdf);
            x64_jcc_rel32(b, 0x83, LRE_FIXUP_OVERFLOW);
            /* lea rax, [rip + push_bc]; mov [r15], rax; mov [r15+8], rdi; add r15, 16 */
            e8(b, 0x48); e8(b, 0x8d); e8(b, 0x05);
            lre_add_fixup(b, b->len, push_bc, 0);
            e32(b, 0);
            e8(b, 0x49); e8(b, 0x89); e8(b, 0x07);
            e8(b, 0x49); e8(b, 0x89); e8(b, 0x7f); e8(b, 8);
            e8(b, 0x49); e8(b, 0x83); e8(b, 0xc7); e8(b, 16);
            if (op == REOP_split_goto_first)
                x64_jmp_rel32(b, tgt);
            pos += 5;
            break;
        }
        default:
            return false;
        }
    }
    if (b->err)
        return false;

    /* Shared fail / backtrack loop */
    b->fail_off = b->len;
    /* cmp r15, rbp; je ret_zero */
    e8(b, 0x49); e8(b, 0x39); e8(b, 0xef);
    e8(b, 0x74); uint32_t j_zero = b->len; e8(b, 0);
    /* sub r15, 16; mov rax, [r15]; mov rdx, [r15+8] */
    e8(b, 0x49); e8(b, 0x83); e8(b, 0xef); e8(b, 16);
    e8(b, 0x49); e8(b, 0x8b); e8(b, 0x07);
    e8(b, 0x49); e8(b, 0x8b); e8(b, 0x57); e8(b, 8);
    /* test rax, rax; js undo_cap (bit 63 == 1 => capture undo; user-space code addr has bit 63 == 0) */
    e8(b, 0x48); e8(b, 0x85); e8(b, 0xc0);
    e8(b, 0x78); uint32_t j_undo = b->len; e8(b, 0);
    /* mov rdi, rdx; jmp rax */
    e8(b, 0x48); e8(b, 0x89); e8(b, 0xd7);
    e8(b, 0xff); e8(b, 0xe0);
    /* undo_cap: not rax; mov [r14 + rax*8], rdx; jmp fail */
    b->code[j_undo] = (uint8_t)(b->len - (j_undo + 1));
    e8(b, 0x48); e8(b, 0xf7); e8(b, 0xd0);
    e8(b, 0x49); e8(b, 0x89); e8(b, 0x14); e8(b, 0xc6);
    x64_jmp_rel32(b, LRE_FIXUP_FAIL);
    /* ret_zero: xor eax, eax; epilogue */
    b->code[j_zero] = (uint8_t)(b->len - (j_zero + 1));
    e8(b, 0x31); e8(b, 0xc0);
    e8(b, 0x41); e8(b, 0x5f); e8(b, 0x41); e8(b, 0x5e);
    e8(b, 0x41); e8(b, 0x5d); e8(b, 0x41); e8(b, 0x5c);
    e8(b, 0x5d); e8(b, 0x5b); e8(b, 0xc3);

    /* Overflow epilogue: return -1 (caller falls back to lre_exec_backtrack) */
    b->overflow_off = b->len;
    e8(b, 0xb8); e32(b, 0xffffffffu);
    e8(b, 0x41); e8(b, 0x5f); e8(b, 0x41); e8(b, 0x5e);
    e8(b, 0x41); e8(b, 0x5d); e8(b, 0x41); e8(b, 0x5c);
    e8(b, 0x5d); e8(b, 0x5b); e8(b, 0xc3);

    /* Align and append bitmap data pool */
    while (b->len & 15u) e8(b, 0x90);
    uint32_t bm_base_off = b->len;
    if (b->len + b->n_bms * 32u > sizeof(b->code))
        return false;
    for (uint32_t i = 0; i < b->n_bms; i++) {
        memcpy(b->code + b->len, b->bms[i], 32);
        b->len += 32;
    }

    /* Patch fixups */
    for (uint32_t i = 0; i < b->n_fixups; i++) {
        LreJitFixup *fx = &b->fixups[i];
        uint32_t tgt_off;
        if (fx->kind == 2) {
            tgt_off = bm_base_off + fx->target_bc * 32u;
        } else if (fx->target_bc == LRE_FIXUP_FAIL) {
            tgt_off = b->fail_off;
        } else if (fx->target_bc == LRE_FIXUP_OVERFLOW) {
            tgt_off = b->overflow_off;
        } else {
            tgt_off = b->bc_to_code[fx->target_bc];
            if (tgt_off == 0xffffffffu) return false;
        }
        int32_t rel = (int32_t)tgt_off - (int32_t)(fx->code_off + 4);
        memcpy(b->code + fx->code_off, &rel, 4);
    }
    return !b->err;
}

#elif defined(__aarch64__)

static inline void a64_emit(LreJitBuf *b, uint32_t insn) {
    if (b->len + 4 > sizeof(b->code)) { b->err = true; return; }
    memcpy(b->code + b->len, &insn, 4);
    b->len += 4;
}

/* ARM64 register allocation:
   x19 = cptr, x20 = cbuf, x21 = cend, x22 = capture, x23 = bt_sp, x24 = bt_limit, x25 = bt_base
   scratch: x0..x7, x9..x15 */

static void a64_b(LreJitBuf *b, uint32_t target_bc) {
    lre_add_fixup(b, b->len, target_bc, 0);
    a64_emit(b, 0x14000000u); /* b . */
}
static void a64_bcond(LreJitBuf *b, uint32_t cond, uint32_t target_bc) {
    lre_add_fixup(b, b->len, target_bc, 1);
    a64_emit(b, 0x54000000u | (cond & 0xfu)); /* b.cond . */
}
/* cmp x19, x21; b.hs fail */
static void a64_check_end(LreJitBuf *b) {
    a64_emit(b, 0xeb15027fu); /* cmp x19, x21 */
    a64_bcond(b, 2 /* hs */, LRE_FIXUP_FAIL);
}
/* Test byte [x19] against bitmap bm_idx; advance x19 on match */
static void a64_emit_bm_test(LreJitBuf *b, int bm_idx) {
    a64_check_end(b);
    a64_emit(b, 0x39400260u); /* ldrb w0, [x19] */
    /* adr x1, bm_idx */
    lre_add_fixup(b, b->len, (uint32_t)bm_idx, 2);
    a64_emit(b, 0x10000001u);
    a64_emit(b, 0x53037c02u); /* lsr w2, w0, #3 */
    a64_emit(b, 0x38624823u); /* ldrb w3, [x1, w2, uxtw] */
    a64_emit(b, 0x12000804u); /* and w4, w0, #7 */
    a64_emit(b, 0x1ac42463u); /* lsr w3, w3, w4 */
    /* tbz w3, #0, fail -> tst w3, #1; b.eq fail */
    a64_emit(b, 0x7200007fu); /* tst w3, #1 */
    a64_bcond(b, 0 /* eq */, LRE_FIXUP_FAIL);
    a64_emit(b, 0x91000673u); /* add x19, x19, #1 */
}
static void a64_emit_save_cap(LreJitBuf *b, uint32_t cap_idx, bool set_null) {
    /* cmp x23, x25; b.eq +7 insns */
    a64_emit(b, 0xeb1902ffu); /* cmp x23, x25 */
    uint32_t skip_off = b->len;
    a64_emit(b, 0x54000000u); /* b.eq skip */
    /* cmp x23, x24; b.hs overflow */
    a64_emit(b, 0xeb1802ffu);
    a64_bcond(b, 2 /* hs */, LRE_FIXUP_OVERFLOW);
    /* movz x0, #(cap_idx<<1)|1 */
    a64_emit(b, 0xd2800000u | ((((cap_idx << 1) | 1u) & 0xffffu) << 5));
    /* ldr x1, [x22, #cap_idx*8] */
    a64_emit(b, 0xf94002c1u | ((cap_idx & 0xfffu) << 10));
    /* stp x0, x1, [x23], #16 */
    a64_emit(b, 0xa88106e0u);
    int32_t rel_skip = (int32_t)(b->len - skip_off) >> 2;
    uint32_t beq_insn = 0x54000000u | (((uint32_t)rel_skip & 0x7ffffu) << 5) | 0u;
    memcpy(b->code + skip_off, &beq_insn, 4);
    if (set_null) {
        /* str xzr, [x22, #cap_idx*8] */
        a64_emit(b, 0xf90002dfu | ((cap_idx & 0xfffu) << 10));
    } else {
        /* str x19, [x22, #cap_idx*8] */
        a64_emit(b, 0xf90002d3u | ((cap_idx & 0xfffu) << 10));
    }
}
static void a64_emit_epilogue(LreJitBuf *b) {
    a64_emit(b, 0xa94367f8u); /* ldp x24, x25, [sp, #48] */
    a64_emit(b, 0xa9425ff6u); /* ldp x22, x23, [sp, #32] */
    a64_emit(b, 0xa94157f4u); /* ldp x20, x21, [sp, #16] */
    a64_emit(b, 0xa8c47bf3u); /* ldp x19, x30, [sp], #64 */
    a64_emit(b, 0xd65f03c0u); /* ret */
}

static bool lre_jit_compile_arch(LreJitBuf *b, const uint8_t *bc, uint32_t bc_len,
                                 uint32_t start_pc, uint8_t capture_count, uint8_t reg_count,
                                 int word_bm_idx)
{
    /* Prologue: save x19..x25, x30 */
    a64_emit(b, 0xa9bc7bf3u); /* stp x19, x30, [sp, #-64]! */
    a64_emit(b, 0xa90157f4u); /* stp x20, x21, [sp, #16] */
    a64_emit(b, 0xa9025ff6u); /* stp x22, x23, [sp, #32] */
    a64_emit(b, 0xa90367f8u); /* stp x24, x25, [sp, #48] */
    /* x19 = x0 (cptr); load fields from x1 (LreJitCtx *) */
    a64_emit(b, 0xaa0003f3u); /* mov x19, x0 */
    a64_emit(b, 0xa9405434u); /* ldp x20, x21, [x1, #0]  (cbuf, cend) */
    a64_emit(b, 0xa9415c36u); /* ldp x22, x23, [x1, #16] (capture, bt_base) */
    a64_emit(b, 0xf9401038u); /* ldr x24, [x1, #32]      (bt_limit) */
    a64_emit(b, 0xaa1703f9u); /* mov x25, x23            (bt_base) */

    uint32_t pos = start_pc;
    while (pos < bc_len && !b->err) {
        b->bc_to_code[pos] = b->len;
        uint8_t op = bc[pos];
        switch (op) {
        case REOP_match:
            a64_emit(b, 0x52800020u); /* mov w0, #1 */
            a64_emit_epilogue(b);
            pos += 1;
            break;
        case REOP_char: {
            uint16_t c = get_u16(bc + pos + 1);
            if (c >= 256) return false;
            a64_check_end(b);
            a64_emit(b, 0x39400260u); /* ldrb w0, [x19] */
            a64_emit(b, 0x7100001fu | (((uint32_t)c & 0xfffu) << 10)); /* cmp w0, #c */
            a64_bcond(b, 1 /* ne */, LRE_FIXUP_FAIL);
            a64_emit(b, 0x91000673u); /* add x19, x19, #1 */
            pos += 3;
            break;
        }
        case REOP_char_i: {
            uint16_t target = get_u16(bc + pos + 1);
            if (target >= 256) return false;
            uint8_t bm[32];
            memset(bm, 0, 32);
            for (int c = 0; c < 256; c++) {
                if ((uint32_t)lre_canonicalize(c, false) == target)
                    lre_bm_set(bm, (uint8_t)c);
            }
            int idx = lre_jit_add_bm(b, bm);
            a64_emit_bm_test(b, idx);
            pos += 3;
            break;
        }
        case REOP_any:
            a64_check_end(b);
            a64_emit(b, 0x91000673u); /* add x19, x19, #1 */
            pos += 1;
            break;
        case REOP_dot:
            a64_check_end(b);
            a64_emit(b, 0x39400260u); /* ldrb w0, [x19] */
            a64_emit(b, 0x7100281fu); /* cmp w0, #10 ('\n') */
            a64_bcond(b, 0 /* eq */, LRE_FIXUP_FAIL);
            a64_emit(b, 0x7100341fu); /* cmp w0, #13 ('\r') */
            a64_bcond(b, 0 /* eq */, LRE_FIXUP_FAIL);
            a64_emit(b, 0x91000673u); /* add x19, x19, #1 */
            pos += 1;
            break;
        case REOP_range:
        case REOP_range_i: {
            int n = get_u16(bc + pos + 1);
            uint8_t bm[32];
            lre_bm_fill_range(bm, bc + pos + 1, op == REOP_range_i);
            int idx = lre_jit_add_bm(b, bm);
            a64_emit_bm_test(b, idx);
            pos += (uint32_t)(3 + 4 * n);
            break;
        }
        case REOP_space:
        case REOP_not_space: {
            uint8_t bm[32];
            lre_bm_fill_space(bm, op == REOP_not_space);
            int idx = lre_jit_add_bm(b, bm);
            a64_emit_bm_test(b, idx);
            pos += 1;
            break;
        }
        case REOP_line_start:
            a64_emit(b, 0xeb14027fu); /* cmp x19, x20 */
            a64_bcond(b, 1 /* ne */, LRE_FIXUP_FAIL);
            pos += 1;
            break;
        case REOP_line_start_m: {
            a64_emit(b, 0xeb14027fu); /* cmp x19, x20 */
            a64_emit(b, 0x540000c0u); /* b.eq +6 insns */
            a64_emit(b, 0x385ff260u); /* ldurb w0, [x19, #-1] */
            a64_emit(b, 0x7100281fu); /* cmp w0, #10 */
            a64_emit(b, 0x54000060u); /* b.eq +3 insns */
            a64_emit(b, 0x7100341fu); /* cmp w0, #13 */
            a64_bcond(b, 1 /* ne */, LRE_FIXUP_FAIL);
            pos += 1;
            break;
        }
        case REOP_line_end:
            a64_emit(b, 0xeb15027fu); /* cmp x19, x21 */
            a64_bcond(b, 1 /* ne */, LRE_FIXUP_FAIL);
            pos += 1;
            break;
        case REOP_line_end_m: {
            a64_emit(b, 0xeb15027fu); /* cmp x19, x21 */
            a64_emit(b, 0x540000c0u); /* b.eq +6 insns */
            a64_emit(b, 0x39400260u); /* ldrb w0, [x19] */
            a64_emit(b, 0x7100281fu); /* cmp w0, #10 */
            a64_emit(b, 0x54000060u); /* b.eq +3 insns */
            a64_emit(b, 0x7100341fu); /* cmp w0, #13 */
            a64_bcond(b, 1 /* ne */, LRE_FIXUP_FAIL);
            pos += 1;
            break;
        }
        case REOP_word_boundary:
        case REOP_word_boundary_i:
        case REOP_not_word_boundary:
        case REOP_not_word_boundary_i: {
            bool is_not = (op == REOP_not_word_boundary || op == REOP_not_word_boundary_i);
            /* adr x1, word_bm */
            lre_add_fixup(b, b->len, (uint32_t)word_bm_idx, 2);
            a64_emit(b, 0x10000001u);
            /* v1 in w5: mov w5, #0; cmp x19, x20; b.eq +7 insns; ldurb w0,[x19,#-1]; ... */
            a64_emit(b, 0x52800005u); /* mov w5, #0 */
            a64_emit(b, 0xeb14027fu); /* cmp x19, x20 */
            a64_emit(b, 0x540000e0u); /* b.eq +7 insns */
            a64_emit(b, 0x385ff260u); /* ldurb w0, [x19, #-1] */
            a64_emit(b, 0x53037c02u); /* lsr w2, w0, #3 */
            a64_emit(b, 0x38624823u); /* ldrb w3, [x1, w2, uxtw] */
            a64_emit(b, 0x12000804u); /* and w4, w0, #7 */
            a64_emit(b, 0x1ac42463u); /* lsr w3, w3, w4 */
            a64_emit(b, 0x12000065u); /* and w5, w3, #1 */
            /* v2 in w6: mov w6, #0; cmp x19, x21; b.hs +7 insns; ldrb w0,[x19]; ... */
            a64_emit(b, 0x52800006u); /* mov w6, #0 */
            a64_emit(b, 0xeb15027fu); /* cmp x19, x21 */
            a64_emit(b, 0x540000e2u); /* b.hs +7 insns */
            a64_emit(b, 0x39400260u); /* ldrb w0, [x19] */
            a64_emit(b, 0x53037c02u); /* lsr w2, w0, #3 */
            a64_emit(b, 0x38624823u); /* ldrb w3, [x1, w2, uxtw] */
            a64_emit(b, 0x12000804u); /* and w4, w0, #7 */
            a64_emit(b, 0x1ac42463u); /* lsr w3, w3, w4 */
            a64_emit(b, 0x12000066u); /* and w6, w3, #1 */
            /* cmp w5, w6; b.eq/b.ne fail */
            a64_emit(b, 0x6b0600bfu); /* cmp w5, w6 */
            a64_bcond(b, is_not ? 1 : 0, LRE_FIXUP_FAIL);
            pos += 1;
            break;
        }
        case REOP_save_start:
        case REOP_save_end: {
            if (pos + 2 > bc_len || bc[pos + 1] >= capture_count) return false;
            uint32_t cap_idx = (uint32_t)bc[pos + 1] * 2u + (op == REOP_save_end ? 1u : 0u);
            a64_emit_save_cap(b, cap_idx, false);
            pos += 2;
            break;
        }
        case REOP_save_reset: {
            if (pos + 3 > bc_len) return false;
            uint32_t s_idx = bc[pos + 1];
            uint32_t e_idx = bc[pos + 2];
            if (e_idx >= capture_count || s_idx > e_idx) return false;
            for (uint32_t i = s_idx; i <= e_idx; i++) {
                a64_emit_save_cap(b, i * 2u, true);
                a64_emit_save_cap(b, i * 2u + 1u, true);
            }
            pos += 3;
            break;
        }
        case REOP_set_char_pos: {
            if (pos + 2 > bc_len || bc[pos + 1] >= reg_count) return false;
            uint32_t cap_idx = (uint32_t)capture_count * 2u + (uint32_t)bc[pos + 1];
            a64_emit_save_cap(b, cap_idx, false);
            pos += 2;
            break;
        }
        case REOP_check_advance: {
            if (pos + 2 > bc_len || bc[pos + 1] >= reg_count) return false;
            uint32_t cap_idx = (uint32_t)capture_count * 2u + (uint32_t)bc[pos + 1];
            /* ldr x0, [x22, #cap_idx*8]; cmp x19, x0; b.eq fail */
            a64_emit(b, 0xf94002c0u | ((cap_idx & 0xfffu) << 10));
            a64_emit(b, 0xeb00027fu); /* cmp x19, x0 */
            a64_bcond(b, 0 /* eq */, LRE_FIXUP_FAIL);
            pos += 2;
            break;
        }
        case REOP_goto: {
            int32_t off = (int32_t)get_u32(bc + pos + 1);
            uint32_t tgt = pos + 5 + (uint32_t)off;
            if (tgt < start_pc || tgt >= bc_len) return false;
            a64_b(b, tgt);
            pos += 5;
            break;
        }
        case REOP_split_goto_first:
        case REOP_split_next_first: {
            int32_t off = (int32_t)get_u32(bc + pos + 1);
            uint32_t tgt = pos + 5 + (uint32_t)off;
            uint32_t next_pc = pos + 5;
            if (tgt < start_pc || tgt >= bc_len) return false;
            uint32_t push_bc = (op == REOP_split_goto_first) ? next_pc : tgt;
            /* cmp x23, x24; b.hs overflow */
            a64_emit(b, 0xeb1802ffu);
            a64_bcond(b, 2 /* hs */, LRE_FIXUP_OVERFLOW);
            /* adr x0, push_bc; stp x0, x19, [x23], #16 */
            lre_add_fixup(b, b->len, push_bc, 3);
            a64_emit(b, 0x10000000u); /* adr x0, . */
            a64_emit(b, 0xa8814ee0u); /* stp x0, x19, [x23], #16 */
            if (op == REOP_split_goto_first)
                a64_b(b, tgt);
            pos += 5;
            break;
        }
        default:
            return false;
        }
    }
    if (b->err)
        return false;

    /* Shared fail / backtrack loop */
    b->fail_off = b->len;
    a64_emit(b, 0xeb1902ffu); /* cmp x23, x25 */
    uint32_t j_zero = b->len;
    a64_emit(b, 0x54000000u); /* b.eq ret_zero */
    a64_emit(b, 0xa9ff06e0u); /* ldp x0, x1, [x23, #-16]! */
    a64_emit(b, 0x37000060u); /* tbnz w0, #0, +3 insns (undo_cap) */
    a64_emit(b, 0xaa0103f3u); /* mov x19, x1 */
    a64_emit(b, 0xd61f0000u); /* br x0 */
    /* undo_cap: */
    a64_emit(b, 0xd341fc00u); /* lsr x0, x0, #1 */
    a64_emit(b, 0xf8207ac1u); /* str x1, [x22, x0, lsl #3] */
    a64_b(b, LRE_FIXUP_FAIL);
    /* ret_zero: */
    int32_t rel_z = (int32_t)(b->len - j_zero) >> 2;
    uint32_t beq_z = 0x54000000u | (((uint32_t)rel_z & 0x7ffffu) << 5) | 0u;
    memcpy(b->code + j_zero, &beq_z, 4);
    a64_emit(b, 0x52800000u); /* mov w0, #0 */
    a64_emit_epilogue(b);

    /* Overflow epilogue: return -1 */
    b->overflow_off = b->len;
    a64_emit(b, 0x12800000u); /* mov w0, #-1 */
    a64_emit_epilogue(b);

    /* Append 32-byte aligned bitmap pool */
    while (b->len & 15u) a64_emit(b, 0xd503201fu); /* nop */
    uint32_t bm_base_off = b->len;
    if (b->len + b->n_bms * 32u > sizeof(b->code))
        return false;
    for (uint32_t i = 0; i < b->n_bms; i++) {
        memcpy(b->code + b->len, b->bms[i], 32);
        b->len += 32;
    }

    /* Patch fixups */
    for (uint32_t i = 0; i < b->n_fixups; i++) {
        LreJitFixup *fx = &b->fixups[i];
        uint32_t tgt_off;
        if (fx->kind == 2) {
            tgt_off = bm_base_off + fx->target_bc * 32u;
        } else if (fx->target_bc == LRE_FIXUP_FAIL) {
            tgt_off = b->fail_off;
        } else if (fx->target_bc == LRE_FIXUP_OVERFLOW) {
            tgt_off = b->overflow_off;
        } else {
            tgt_off = b->bc_to_code[fx->target_bc];
            if (tgt_off == 0xffffffffu) return false;
        }
        uint32_t insn;
        memcpy(&insn, b->code + fx->code_off, 4);
        int32_t byte_delta = (int32_t)tgt_off - (int32_t)fx->code_off;
        if (fx->kind == 0) {
            /* b imm26 */
            insn |= ((uint32_t)(byte_delta >> 2) & 0x03ffffffu);
        } else if (fx->kind == 1) {
            /* b.cond imm19 */
            if (byte_delta < -(1 << 20) || byte_delta >= (1 << 20)) return false;
            insn |= (((uint32_t)(byte_delta >> 2) & 0x7ffffu) << 5);
        } else {
            /* adr rd, imm21 (kind 2 = bm, kind 3 = code label) */
            if (byte_delta < -(1 << 20) || byte_delta >= (1 << 20)) return false;
            uint32_t u = (uint32_t)byte_delta;
            insn |= ((u & 3u) << 29) | (((u >> 2) & 0x7ffffu) << 5);
        }
        memcpy(b->code + fx->code_off, &insn, 4);
    }
    return !b->err;
}
#endif

static LreJitEntry *lre_jit_get_or_compile(const uint8_t *bc_buf)
{
    uint32_t bc_len = get_u32(bc_buf + RE_HEADER_BYTECODE_LEN);
    uint16_t re_flags = get_u16(bc_buf + RE_HEADER_FLAGS);
    uint64_t h = lre_jit_hash_bc(bc_buf + RE_HEADER_LEN, bc_len);
    uint32_t slot = (uint32_t)(((uintptr_t)bc_buf >> 4) ^ h) & (LRE_JIT_CACHE_SIZE - 1);
    LreJitEntry *e = &lre_jit_cache[slot];
    if (likely(e->bc_buf == bc_buf && e->bc_len == bc_len &&
               e->re_flags == re_flags && e->bc_hash == h)) {
        return e;
    }

    /* Evict old code if any */
    if (e->code_mem) {
        munmap(e->code_mem, e->code_size);
        e->code_mem = NULL;
        e->code_size = 0;
        e->fn = NULL;
    }

    memset(e, 0, sizeof(*e));
    e->bc_buf = bc_buf;
    e->bc_len = bc_len;
    e->re_flags = re_flags;
    e->capture_count = bc_buf[RE_HEADER_CAPTURE_COUNT];
    e->bc_hash = h;

    const uint8_t *bc = bc_buf + RE_HEADER_LEN;
    uint32_t body_pc = 0;
    if (!(re_flags & LRE_FLAG_STICKY) && bc_len >= 13 &&
        bc[0] == REOP_split_goto_first && get_u32(bc + 1) == 6 &&
        bc[5] == REOP_any && bc[6] == REOP_goto && (int32_t)get_u32(bc + 7) == -11) {
        e->is_unanchored = 1;
        body_pc = 11;
    }

    /* Layer 1: Analyze prefix / anchor / first-byte bitmap */
    if (e->is_unanchored && body_pc + 2 <= bc_len && bc[body_pc] == REOP_save_start && bc[body_pc + 1] == 0) {
        uint32_t p = body_pc + 2;
        if (p < bc_len && bc[p] == REOP_line_start) {
            e->accel_kind = LRE_ACCEL_ANCHOR_START;
        } else if (p < bc_len && bc[p] == REOP_line_start_m) {
            e->accel_kind = LRE_ACCEL_ANCHOR_START_M;
        } else {
            /* Check for exact ASCII literal prefix */
            uint32_t lp = p;
            uint8_t plen = 0;
            while (lp + 3 <= bc_len && bc[lp] == REOP_char && plen < LRE_JIT_MAX_PREFIX) {
                uint16_t ch = get_u16(bc + lp + 1);
                if (ch >= 256) break;
                e->prefix[plen++] = (uint8_t)ch;
                lp += 3;
            }
            if (plen > 0) {
                e->prefix_len = plen;
                if (e->capture_count == 1 && lp + 3 == bc_len &&
                    bc[lp] == REOP_save_end && bc[lp + 1] == 0 && bc[lp + 2] == REOP_match) {
                    e->accel_kind = LRE_ACCEL_EXACT_LITERAL;
                    return e; /* No native JIT needed: memchr+memcmp handles it directly! */
                }
                e->accel_kind = LRE_ACCEL_PREFIX;
            } else {
                uint8_t fbm[32];
                memset(fbm, 0, 32);
                if (lre_compute_first_bm(bc, bc_len, p, fbm, 0) &&
                    !lre_bm_is_full(fbm) && !lre_bm_is_empty(fbm)) {
                    memcpy(e->first_bm, fbm, 32);
                    e->accel_kind = LRE_ACCEL_FIRST_BM;
                }
            }
        }
    }

    /* Layer 2: Compile body to native machine code (for 8-bit non-unicode regexes) */
    if (!(re_flags & (LRE_FLAG_UNICODE | LRE_FLAG_UNICODE_SETS)) && bc_len <= LRE_JIT_MAX_BC) {
        LreJitBuf *jb = (LreJitBuf *)malloc(sizeof(LreJitBuf));
        if (jb) {
            jb->len = 0;
            jb->n_bms = 0;
            jb->n_fixups = 0;
            jb->err = false;
            memset(jb->bc_to_code, 0xff, sizeof(uint32_t) * (bc_len + 1));
            uint8_t wbm[32];
            lre_bm_fill_word(wbm);
            int word_bm_idx = lre_jit_add_bm(jb, wbm);
            if (lre_jit_compile_arch(jb, bc, bc_len, body_pc, e->capture_count,
                                     bc_buf[RE_HEADER_REGISTER_COUNT], word_bm_idx)) {
                size_t msz = (jb->len + 4095u) & ~4095u;
#if defined(__APPLE__) && defined(__aarch64__)
                void *mem = mmap(NULL, msz, PROT_READ | PROT_WRITE | PROT_EXEC,
                                 MAP_PRIVATE | MAP_ANONYMOUS | MAP_JIT, -1, 0);
                if (mem != MAP_FAILED) {
                    pthread_jit_write_protect_np(0);
                    memcpy(mem, jb->code, jb->len);
                    pthread_jit_write_protect_np(1);
                    sys_icache_invalidate(mem, jb->len);
                    e->code_mem = (uint8_t *)mem;
                    e->code_size = msz;
                    e->fn = (LreJitMatchFn)mem;
                }
#else
                void *mem = mmap(NULL, msz, PROT_READ | PROT_WRITE,
                                 MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
                if (mem != MAP_FAILED) {
                    memcpy(mem, jb->code, jb->len);
#if defined(__aarch64__)
                    __builtin___clear_cache((char *)mem, (char *)mem + jb->len);
#endif
                    if (mprotect(mem, msz, PROT_READ | PROT_EXEC) == 0) {
                        e->code_mem = (uint8_t *)mem;
                        e->code_size = msz;
                        e->fn = (LreJitMatchFn)mem;
                    } else {
                        munmap(mem, msz);
                    }
                }
#endif
            }
            free(jb);
        }
    }
    return e;
}

/* Returns: 1 = match, 0 = no match, < 0 = error, -2 = fallback to lre_exec_backtrack */
static int lre_jit_exec(REExecContext *s, uint8_t **capture, const uint8_t *bc_buf,
                        const uint8_t *cbuf, int cindex, int clen,
                        int cbuf_type)
{
    if (cbuf_type != 0 || !lre_jit_is_enabled())
        return -2;
    uint16_t re_flags = get_u16(bc_buf + RE_HEADER_FLAGS);
    if (re_flags & (LRE_FLAG_UNICODE | LRE_FLAG_UNICODE_SETS))
        return -2;

    LreJitEntry *e = lre_jit_get_or_compile(bc_buf);
    const uint8_t *cend = cbuf + clen;
    const uint8_t *p = cbuf + cindex;

    /* Super-fast exact literal path (memchr + memcmp) */
    if (e->accel_kind == LRE_ACCEL_EXACT_LITERAL) {
        uint8_t plen = e->prefix_len;
        if (plen == 1) {
            const uint8_t *hit = (const uint8_t *)memchr(p, e->prefix[0], (size_t)(cend - p));
            if (!hit) return 0;
            capture[0] = (uint8_t *)hit;
            capture[1] = (uint8_t *)(hit + 1);
            return 1;
        }
        const uint8_t *limit = cend - plen;
        uint8_t c0 = e->prefix[0];
        while (p <= limit) {
            const uint8_t *hit = (const uint8_t *)memchr(p, c0, (size_t)(limit - p + 1));
            if (!hit) return 0;
            if (memcmp(hit + 1, e->prefix + 1, plen - 1) == 0) {
                capture[0] = (uint8_t *)hit;
                capture[1] = (uint8_t *)(hit + plen);
                return 1;
            }
            p = hit + 1;
        }
        return 0;
    }

    /* Fast ^ anchor early exit even without native JIT */
    if (e->accel_kind == LRE_ACCEL_ANCHOR_START && cindex > 0)
        return 0;

    /* Layer 1 acceleration even when Layer 2 native JIT couldn't compile (e.g. lookahead/{m,n}/backref) */
    if (!e->fn) {
        if (e->is_unanchored && e->accel_kind == LRE_ACCEL_PREFIX) {
            uint8_t plen = e->prefix_len;
            uint8_t c0 = e->prefix[0];
            const uint8_t *limit = cend - plen;
            const uint8_t *body = bc_buf + RE_HEADER_LEN + 11;
            while (p <= limit) {
                const uint8_t *hit = (const uint8_t *)memchr(p, c0, (size_t)(limit - p + 1));
                if (!hit) return 0;
                if (plen == 1 || memcmp(hit + 1, e->prefix + 1, plen - 1) == 0) {
                    intptr_t r = lre_exec_backtrack(s, capture, body, hit);
                    if (r != 0) return (int)r;
                }
                p = hit + 1;
            }
            return 0;
        }
        if (e->is_unanchored && e->accel_kind == LRE_ACCEL_FIRST_BM) {
            const uint8_t *bm = e->first_bm;
            const uint8_t *body = bc_buf + RE_HEADER_LEN + 11;
            while (p < cend) {
                while (p < cend && !(bm[*p >> 3] & (1u << (*p & 7))))
                    p++;
                if (p >= cend) return 0;
                intptr_t r = lre_exec_backtrack(s, capture, body, p);
                if (r != 0) return (int)r;
                p++;
            }
            return 0;
        }
        return -2;
    }

    uint64_t bt_stack[4096];
    LreJitCtx jctx;
    jctx.cbuf = cbuf;
    jctx.cend = cend;
    jctx.capture = capture;
    jctx.bt_base = bt_stack;
    jctx.bt_limit = bt_stack + (sizeof(bt_stack) / sizeof(bt_stack[0])) - 4;

    int cap_slots = e->capture_count * 2;
    for (int i = 0; i < cap_slots; i++)
        capture[i] = NULL;

    if (!e->is_unanchored || e->accel_kind == LRE_ACCEL_ANCHOR_START) {
        int r = e->fn(p, &jctx);
        return (r < 0) ? -2 : r;
    }

    /* Unanchored search loop with Layer 1 acceleration */
    if (e->accel_kind == LRE_ACCEL_PREFIX) {
        uint8_t plen = e->prefix_len;
        uint8_t c0 = e->prefix[0];
        const uint8_t *limit = cend - plen;
        while (p <= limit) {
            const uint8_t *hit = (const uint8_t *)memchr(p, c0, (size_t)(limit - p + 1));
            if (!hit) return 0;
            if (plen == 1 || memcmp(hit + 1, e->prefix + 1, plen - 1) == 0) {
                int r = e->fn(hit, &jctx);
                if (r != 0) return (r < 0) ? -2 : 1;
            }
            p = hit + 1;
        }
        return 0;
    }

    if (e->accel_kind == LRE_ACCEL_FIRST_BM) {
        const uint8_t *bm = e->first_bm;
        while (p < cend) {
            while (p < cend && !(bm[*p >> 3] & (1u << (*p & 7))))
                p++;
            if (p >= cend) return 0;
            int r = e->fn(p, &jctx);
            if (r != 0) return (r < 0) ? -2 : 1;
            p++;
        }
        return 0;
    }

    if (e->accel_kind == LRE_ACCEL_ANCHOR_START_M) {
        while (p <= cend) {
            if (p == cbuf || p[-1] == '\n' || p[-1] == '\r') {
                int r = e->fn(p, &jctx);
                if (r != 0) return (r < 0) ? -2 : 1;
            }
            if (p >= cend) break;
            /* Advance to next '\n' or '\r' */
            while (p < cend && *p != '\n' && *p != '\r')
                p++;
            if (p < cend) p++;
        }
        return 0;
    }

    /* General unanchored scan */
    while (p <= cend) {
        int r = e->fn(p, &jctx);
        if (r != 0) return (r < 0) ? -2 : 1;
        p++;
    }
    return 0;
}

#endif /* (__linux__ || __APPLE__) && (__x86_64__ || __aarch64__) */
#endif /* LRE_JIT_H */
