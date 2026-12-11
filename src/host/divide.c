/*
 * Integer division by zero, as the GameCube does it (decision 0043).
 *
 * The Gekko's divw and divwu never trap. Dividing by zero, or INT_MIN by -1, leaves a
 * quotient of -1 when the dividend is negative and 0 otherwise (divwu: 0); a remainder,
 * which CodeWarrior computes as dividend - quotient * divisor, comes out as the dividend.
 * Retail divides by values from its data that can be 0: the Antonio boss's rising
 * particles take `opacity / config->fade_out` with a fade_out of 0
 * (battle_command_rising_particles_task, command_fades.c), and porting rules lists
 * several more. arm64 (the Mac, Android) gives 0 without trapping, but x86-64 raises
 * #DE and the game died (Windows 0xC0000094, Linux SIGFPE).
 *
 * On x86-64 this catches the fault, decodes the div or idiv at the faulting address,
 * writes the Gekko's quotient and remainder into the registers the instruction would
 * have written, steps over it and carries on, logging each address once. Anything it
 * does not recognise is left to crash as before.
 */
#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE /* REG_RIP and the other ucontext register names */
#endif
#include "platform.h"

#include <stdint.h>
#include <string.h>

#if defined(__x86_64__) || defined(_M_X64)

#define MODULE "skies::divide"

/* The faulting addresses already logged, so a divide in a per-frame loop logs once. */
static uintptr_t logged[64];
static int logged_count;

static void log_once(uintptr_t address, int width, int signed_divide) {
    for (int i = 0; i < logged_count; i++) {
        if (logged[i] == address) {
            return;
        }
    }
    if (logged_count < (int)(sizeof(logged) / sizeof(logged[0]))) {
        logged[logged_count++] = address;
    }
    skies_log(SKIES_LOG_WARNING, MODULE,
              "%d-bit %s by zero (or overflow) at %p: carried on with the GameCube's result (decision 0043)", width,
              signed_divide ? "idiv" : "div", (void *)address);
}

/* A decoded div or idiv: its length, operand width, kind, and how to find its divisor. */
typedef struct {
    int length;
    int width;         /* 8, 16, 32 or 64 */
    int signed_divide; /* idiv */
    int rex;           /* the REX prefix, 0 for none (an 8-bit register then names AH..BH for 4..7) */
    int is_register;   /* the divisor is register `base`; else memory at base + index * scale + disp */
    int base, index, scale; /* register numbers 0-15 (rax, rcx, rdx, rbx, rsp, rbp, rsi, rdi, r8-r15); -1 for none */
    int rip_relative;
    int64_t disp;
} Divide;

/*
 * Decodes the instruction at `code`: a div or idiv (F7 /6 or /7, 16 bits with 0x66, 64 with
 * REX.W; F6 /6 or /7 for 8 bits). clang divides two s16 or u8 values with the narrow forms
 * when the result is stored narrow (the Antonio crash was an idivw). Returns 0 for anything
 * else (fs/gs operands, lock), which then crashes as before.
 */
static int decode(const uint8_t *code, Divide *out) {
    int at = 0;
    int rex = 0;
    int operand16 = 0;
    for (;; at++) {
        if (code[at] == 0x66) {
            operand16 = 1;
        } else if (code[at] == 0x2E || code[at] == 0x3E || code[at] == 0x26 || code[at] == 0x36 ||
                   code[at] == 0x67) {
        } else {
            break;
        }
    }
    if (code[at] == 0xF0 || code[at] == 0xF2 || code[at] == 0xF3 || code[at] == 0x64 || code[at] == 0x65) {
        return 0;
    }
    if ((code[at] & 0xF0) == 0x40) {
        rex = code[at++];
    }
    uint8_t opcode = code[at++];
    if (opcode != 0xF7 && opcode != 0xF6) {
        return 0;
    }
    uint8_t modrm = code[at++];
    int mod = modrm >> 6, reg = (modrm >> 3) & 7, rm = modrm & 7;
    if (reg != 6 && reg != 7) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    out->base = out->index = -1;
    out->scale = 1;
    out->rex = rex;
    if (mod == 3) {
        out->is_register = 1;
        out->base = rm | ((rex & 1) << 3);
    } else {
        if (rm == 4) {
            uint8_t sib = code[at++];
            int index = ((sib >> 3) & 7) | ((rex & 2) << 2);
            out->scale = 1 << (sib >> 6);
            out->index = index == 4 ? -1 : index;
            if (mod == 0 && (sib & 7) == 5) {
                int32_t disp;
                memcpy(&disp, code + at, 4);
                out->disp = disp;
                at += 4;
            } else {
                out->base = (sib & 7) | ((rex & 1) << 3);
            }
        } else if (mod == 0 && rm == 5) {
            int32_t disp;
            memcpy(&disp, code + at, 4);
            out->disp = disp;
            out->rip_relative = 1;
            at += 4;
        } else {
            out->base = rm | ((rex & 1) << 3);
        }
        if (mod == 1) {
            out->disp += (int8_t)code[at];
            at += 1;
        } else if (mod == 2) {
            int32_t disp;
            memcpy(&disp, code + at, 4);
            out->disp += disp;
            at += 4;
        }
    }
    out->width = opcode == 0xF6 ? 8 : (rex & 0x08) != 0 ? 64 : operand16 ? 16 : 32;
    out->signed_divide = reg == 7;
    out->length = at;
    return at;
}

/* `value`'s low `width` bits, sign- or zero-extended. */
static int64_t extend(uint64_t value, int width, int is_signed) {
    if (width == 64) {
        return (int64_t)value;
    }
    uint64_t mask = (1ull << width) - 1;
    value &= mask;
    if (is_signed && (value >> (width - 1)) != 0) {
        value |= ~mask;
    }
    return (int64_t)value;
}

/* The divisor, read from the registers (regs[0..15]) or memory the instruction names. */
static int64_t divisor(const Divide *d, const uint64_t regs[16], uintptr_t rip) {
    uint64_t value = 0;
    if (d->is_register) {
        if (d->width == 8 && d->rex == 0 && d->base >= 4 && d->base < 8) {
            value = regs[d->base - 4] >> 8; /* AH, CH, DH, BH */
        } else {
            value = regs[d->base];
        }
    } else {
        uintptr_t address = (uintptr_t)d->disp;
        if (d->rip_relative) {
            address += rip + (uintptr_t)d->length;
        }
        if (d->base >= 0) {
            address += (uintptr_t)regs[d->base];
        }
        if (d->index >= 0) {
            address += (uintptr_t)regs[d->index] * (uintptr_t)d->scale;
        }
        memcpy(&value, (const void *)address, (size_t)(d->width / 8));
    }
    return extend(value, d->width, d->signed_divide);
}

/*
 * Writes the Gekko's quotient and remainder into rax and rdx as the instruction would
 * (8 bits: AL and AH; 16: AX and DX, keeping the registers' other bits; 32: zero-extended).
 * The Gekko divides 32-bit values: by zero, the quotient is -1 for a negative dividend and
 * 0 otherwise (divwu: 0), and CodeWarrior's remainder, a - q * b, is the dividend. 32- and
 * 64-bit MIN / -1 gives -1 and MIN - 1. A narrow overflow (an s16 -32768 / -1, which x86
 * faults on and the Gekko divides as 32 bits) gives the 32-bit quotient's low bits.
 * Returns 0, changing nothing, when the divisor is neither 0 nor an overflow's.
 */
static int gekko_result(const Divide *d, int64_t by, uint64_t *rax, uint64_t *rdx) {
    int width = d->width;
    /* The dividend: AX for 8 bits, else the low `width` bits of RAX (RDX holds its extension). */
    int64_t a = extend(*rax, width == 8 ? 16 : width, d->signed_divide);
    int64_t q, r;
    if (by == 0) {
        q = d->signed_divide && a < 0 ? -1 : 0;
        r = a;
    } else if (width >= 32) {
        int64_t min = width == 32 ? INT32_MIN : INT64_MIN;
        if (!d->signed_divide || a != min || by != -1) {
            return 0;
        }
        q = -1;
        r = (int64_t)((uint64_t)a - 1u);
    } else {
        q = a / by; /* fits easily: a narrow overflow, done in 64 bits */
        r = a % by;
    }
    switch (width) {
    case 8:
        *rax = (*rax & ~0xFFFFull) | (((uint64_t)r & 0xFF) << 8) | ((uint64_t)q & 0xFF);
        break;
    case 16:
        *rax = (*rax & ~0xFFFFull) | ((uint64_t)q & 0xFFFF);
        *rdx = (*rdx & ~0xFFFFull) | ((uint64_t)r & 0xFFFF);
        break;
    case 32:
        *rax = (uint32_t)q;
        *rdx = (uint32_t)r;
        break;
    default:
        *rax = (uint64_t)q;
        *rdx = (uint64_t)r;
        break;
    }
    return 1;
}

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static LONG CALLBACK divide_fault(EXCEPTION_POINTERS *info) {
    DWORD code = info->ExceptionRecord->ExceptionCode;
    if (code != EXCEPTION_INT_DIVIDE_BY_ZERO && code != EXCEPTION_INT_OVERFLOW) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    CONTEXT *context = info->ContextRecord;
    /* Only the game's own code: a DLL that divides by zero keeps its own handling. */
    static uintptr_t image_start, image_end;
    if (image_start == 0) {
        HMODULE self = GetModuleHandleW(NULL);
        IMAGE_NT_HEADERS *headers =
            (IMAGE_NT_HEADERS *)((uint8_t *)self + ((IMAGE_DOS_HEADER *)self)->e_lfanew);
        image_start = (uintptr_t)self;
        image_end = image_start + headers->OptionalHeader.SizeOfImage;
    }
    if ((uintptr_t)context->Rip < image_start || (uintptr_t)context->Rip >= image_end) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    Divide d;
    if (decode((const uint8_t *)context->Rip, &d) == 0) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const uint64_t regs[16] = {context->Rax, context->Rcx, context->Rdx, context->Rbx, context->Rsp, context->Rbp,
                               context->Rsi, context->Rdi, context->R8,  context->R9,  context->R10, context->R11,
                               context->R12, context->R13, context->R14, context->R15};
    uint64_t rax = context->Rax, rdx = context->Rdx;
    if (!gekko_result(&d, divisor(&d, regs, (uintptr_t)context->Rip), &rax, &rdx)) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    context->Rax = rax;
    context->Rdx = rdx;
    log_once((uintptr_t)context->Rip, d.width, d.signed_divide);
    context->Rip += (DWORD64)d.length;
    return EXCEPTION_CONTINUE_EXECUTION;
}

void skies_divide_by_zero_install(void) {
    static int installed;
    if (!installed) {
        installed = AddVectoredExceptionHandler(1, divide_fault) != NULL;
    }
}

int skies_divide_by_zero_installed(void) {
    return 1;
}

#elif defined(__linux__)
#include <signal.h>
#include <ucontext.h>

static int installed;

static void divide_fault(int sig, siginfo_t *info, void *data) {
    ucontext_t *context = (ucontext_t *)data;
    greg_t *gregs = context->uc_mcontext.gregs;
    Divide d;
    if ((info->si_code != FPE_INTDIV && info->si_code != FPE_INTOVF) ||
        decode((const uint8_t *)gregs[REG_RIP], &d) == 0) {
        /* Not a division this knows: crash as before, on the instruction's second try. */
        signal(sig, SIG_DFL);
        return;
    }
    const uint64_t regs[16] = {
        (uint64_t)gregs[REG_RAX], (uint64_t)gregs[REG_RCX], (uint64_t)gregs[REG_RDX], (uint64_t)gregs[REG_RBX],
        (uint64_t)gregs[REG_RSP], (uint64_t)gregs[REG_RBP], (uint64_t)gregs[REG_RSI], (uint64_t)gregs[REG_RDI],
        (uint64_t)gregs[REG_R8],  (uint64_t)gregs[REG_R9],  (uint64_t)gregs[REG_R10], (uint64_t)gregs[REG_R11],
        (uint64_t)gregs[REG_R12], (uint64_t)gregs[REG_R13], (uint64_t)gregs[REG_R14], (uint64_t)gregs[REG_R15]};
    uint64_t rax = regs[0], rdx = regs[2];
    if (!gekko_result(&d, divisor(&d, regs, (uintptr_t)gregs[REG_RIP]), &rax, &rdx)) {
        signal(sig, SIG_DFL);
        return;
    }
    gregs[REG_RAX] = (greg_t)rax;
    gregs[REG_RDX] = (greg_t)rdx;
    log_once((uintptr_t)gregs[REG_RIP], d.width, d.signed_divide);
    gregs[REG_RIP] += d.length;
}

void skies_divide_by_zero_install(void) {
    struct sigaction action;
    if (installed) {
        return;
    }
    memset(&action, 0, sizeof(action));
    action.sa_sigaction = divide_fault;
    action.sa_flags = SA_SIGINFO | SA_NODEFER;
    sigemptyset(&action.sa_mask);
    installed = sigaction(SIGFPE, &action, NULL) == 0;
}

int skies_divide_by_zero_installed(void) {
    return installed;
}

#else
void skies_divide_by_zero_install(void) {}
int skies_divide_by_zero_installed(void) {
    return 0;
}
#endif

#else /* arm64 does not trap: a division by zero gives 0 */
void skies_divide_by_zero_install(void) {}
int skies_divide_by_zero_installed(void) {
    return 0;
}
#endif
