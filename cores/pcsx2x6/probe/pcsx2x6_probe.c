/*
 * pcsx2x6-probe: what PCSX2X6's memory needs of the PS5, checked on the console before its core is ported
 * (docs/SYSTEM246.md, step 1). SystemStation runs it once inside the app, whose memory is a big app's
 * (src/core/system246_probe.c); it is also a payload for the ELF loader (port 9021), its report coming back over the
 * connection. xbased-probe (cores/xbased/probe) found out what single mappings and faults do. This one holds
 * everything the emulator holds at once, at its sizes, with a System 246's 128 MB instead of a PS2's 32:
 *
 *   1. the data block, direct memory: the EE's 128 MB, the IOP's, the VUs' and the vtlb's tables (176 MB)
 *   2. the recompilers' code, direct memory made executable (112 MB), near the app's code or anywhere
 *   3. the fastmem area: 4 GiB of reserved addresses, clear of the GPU's window (8 to 12 GiB)
 *   4. the EE's RAM mapped into it a 16 KiB page at a time, at the five addresses the EE sees it at (40960 mappings)
 *   5. a page unmapped, reserved again and mapped elsewhere, as the EE's TLB changes
 *   6. fastmem's fault: generated code writes to an address with nothing mapped, the handler reads the instruction's
 *      address and that it was a write from the signal's context, writes a jump over the instruction, and the code goes
 *      on by its slow path; on the main thread and on another
 *   7. a page of RAM made read-only in both places, as the recompiler does to pages it has compiled: a write faults,
 *      the handler opens it, the write goes in
 *   8. what such a fault costs
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#if !defined(__PROSPERO__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE 1
#endif
#include <errno.h>
#include <pthread.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>

#if defined(__PROSPERO__)
#include <ps5platform/exec.h>
#include <ps5platform/kernel.h>
#define LOG_DIR "/data/SystemStation"
#define MAP_AT 0x10 /* sceKernelMapDirectMemory: exactly there */
#else /* a PC, to try it: a memfd stands in for direct memory */
#define LOG_DIR "/tmp"
#endif
#define LOG_PATH LOG_DIR "/pcsx2x6-probe.log"

#define MIB (1024u * 1024u)
#define GIB4 (1ull << 32)
#define PAGE 0x4000u
#define RAM_SIZE (128u * MIB)
#define DATA_SIZE (176u * MIB)
#define CODE_SIZE (112u * MIB)
#define AREA_HINT 0x300000000ull /* above the GPU's window, which a reservation would otherwise fill */

/* where the EE sees its RAM: kuseg, its uncached and accelerated copies, kseg0 and kseg1 */
static const uint32_t MIRRORS[] = {0x00000000u, 0x20000000u, 0x30000000u, 0x80000000u, 0xA0000000u};
#define MIRROR_COUNT (sizeof(MIRRORS) / sizeof(MIRRORS[0]))

static FILE *log_file;
static int quiet; /* in the app: the report to the log only */
static int passed, failed;

__attribute__((format(printf, 1, 2))) static void say(const char *fmt, ...)
{
    char line[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    if (!quiet)
    {
        fputs(line, stdout);
        fflush(stdout);
    }
    if (log_file)
    {
        fputs(line, log_file);
        fflush(log_file); /* a crash keeps what came before it */
    }
}

static bool result(bool ok, const char *what)
{
    say("  [%s] %s\n", ok ? "PASS" : "FAIL", what);
    ok ? ++passed : ++failed;
    return ok;
}

static double now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}

/* ------------------------------------------------------------------ memory */

static uint8_t *data, *code, *area;
#if defined(__PROSPERO__)
static int64_t data_phys = -1;
#else
static int data_fd = -1;
#endif

static bool data_alloc(void)
{
#if defined(__PROSPERO__)
    /* PS5SX2's kind of memory and protection (the GPU reads it too), then plain CPU memory */
    static const struct { int type, prot; } KINDS[] = {{12, 0x33}, {0, 0x33}, {0, 0x3}};
    for (size_t i = 0; i < sizeof(KINDS) / sizeof(KINDS[0]); ++i)
    {
        int rc = sceKernelAllocateDirectMemory(0, (int64_t)sceKernelGetDirectMemorySize(), DATA_SIZE, 0x200000,
                                               KINDS[i].type, &data_phys);
        void *at = (void *)0x600000000ull; /* a hint */
        const int rc2 = rc < 0 ? rc : sceKernelMapDirectMemory(&at, DATA_SIZE, KINDS[i].prot, 0, data_phys, 0x200000);
        say("  direct memory, type %d, protection %#x: %#x, mapped %#x at %p\n", KINDS[i].type,
            (unsigned)KINDS[i].prot, (unsigned)rc, (unsigned)rc2, rc2 < 0 ? NULL : at);
        if (rc2 >= 0)
        {
            data = at;
            return true;
        }
        if (rc >= 0)
            sceKernelReleaseDirectMemory(data_phys, DATA_SIZE);
        data_phys = -1;
    }
    return false;
#else
    data_fd = memfd_create("pcsx2x6-probe", 0);
    if (data_fd < 0 || ftruncate(data_fd, DATA_SIZE) != 0)
        return false;
    void *at = mmap(NULL, DATA_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, data_fd, 0);
    data = at == MAP_FAILED ? NULL : at;
    return data != NULL;
#endif
}

static uint8_t *code_alloc(uintptr_t near)
{
#if defined(__PROSPERO__)
    return ps5_exec_allocate(CODE_SIZE, near);
#else
    (void)near;
    void *at = mmap(NULL, CODE_SIZE, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    return at == MAP_FAILED ? NULL : at;
#endif
}

static void code_free(void *at)
{
#if defined(__PROSPERO__)
    ps5_exec_release(at);
#else
    munmap(at, CODE_SIZE);
#endif
}

static bool area_reserve(void)
{
#if defined(__PROSPERO__)
    void *at = (void *)AREA_HINT;
    const int rc = sceKernelReserveVirtualRange(&at, GIB4, 0, 0x10000);
    say("  sceKernelReserveVirtualRange(4 GiB, from 12 GiB): %#x at %p\n", (unsigned)rc, rc < 0 ? NULL : at);
    area = rc < 0 ? NULL : at;
#else
    void *at = mmap((void *)AREA_HINT, GIB4, PROT_NONE, MAP_ANONYMOUS | MAP_PRIVATE | MAP_NORESERVE, -1, 0);
    area = at == MAP_FAILED ? NULL : at;
#endif
    return area != NULL;
}

/* size bytes of the data block, from offset, seen at `at` in the area: 0, or the error */
static int view_map(uint8_t *at, size_t offset, size_t size)
{
#if defined(__PROSPERO__)
    void *got = at;
    const int rc = sceKernelMapDirectMemory(&got, size, 0x3, MAP_AT, data_phys + (int64_t)offset, PAGE);
    return rc < 0 ? rc : got == at ? 0 : -1;
#else
    return mmap(at, size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, data_fd, (off_t)offset) == at ? 0 : errno;
#endif
}

/* taken away, its addresses reserved again so that nothing else lands there */
static int view_unmap(uint8_t *at, size_t size)
{
#if defined(__PROSPERO__)
    int rc = sceKernelMunmap(at, size);
    void *got = at;
    if (rc >= 0)
        rc = sceKernelReserveVirtualRange(&got, size, MAP_AT, 0);
    return rc < 0 ? rc : got == at ? 0 : -1;
#else
    return mmap(at, size, PROT_NONE, MAP_ANONYMOUS | MAP_PRIVATE | MAP_FIXED | MAP_NORESERVE, -1, 0) == at ? 0 : errno;
#endif
}

static int protect(void *at, size_t size, bool writable)
{
#if defined(__PROSPERO__)
    return sceKernelMprotect(at, size, writable ? 0x3 : 0x1);
#else
    return mprotect(at, size, writable ? PROT_READ | PROT_WRITE : PROT_READ);
#endif
}

static void all_free(void)
{
    if (area)
#if defined(__PROSPERO__)
        sceKernelMunmap(area, GIB4);
#else
        munmap(area, GIB4);
#endif
    if (code)
        code_free(code);
#if defined(__PROSPERO__)
    if (data)
        sceKernelMunmap(data, DATA_SIZE);
    if (data_phys >= 0)
        sceKernelReleaseDirectMemory(data_phys, DATA_SIZE);
    data_phys = -1;
#else
    if (data)
        munmap(data, DATA_SIZE);
    if (data_fd >= 0)
        close(data_fd);
    data_fd = -1;
#endif
    data = code = area = NULL;
}

/* ------------------------------------------------------------------ faults */

enum
{
    MODE_UNEXPECTED, /* a fault no test asked for: back to the test */
    MODE_BACKPATCH,  /* fastmem's: a jump to the slow path written over the instruction */
    MODE_OPEN,       /* a compiled page's: opened, and the write runs again */
};

static volatile int fault_mode, fault_count, fault_sig;
static volatile uintptr_t fault_addr;
static uint8_t *volatile open_page[2];
static sigjmp_buf recover;

/* The PS5's signal context has FreeBSD's registers 0x30 bytes later than its headers say (PS5SX2, LindberghStation):
 * the mcontext at 0x40, rip and the error code at 0xa0 and 0x98 in it */
#if defined(__PROSPERO__)
#define CONTEXT_RIP ((0x40 + 0xa0) / 8)
#define CONTEXT_ERR ((0x40 + 0x98) / 8)
static uint64_t context_rip(void *ctx) { return ((uint64_t *)ctx)[CONTEXT_RIP]; }
static uint64_t context_err(void *ctx) { return ((uint64_t *)ctx)[CONTEXT_ERR]; }
#else
static uint64_t context_rip(void *ctx) { return (uint64_t)((ucontext_t *)ctx)->uc_mcontext.gregs[REG_RIP]; }
static uint64_t context_err(void *ctx) { return (uint64_t)((ucontext_t *)ctx)->uc_mcontext.gregs[REG_ERR]; }
#endif

/* The generated function: void f(uint32_t *fast, uint32_t *slow, uint32_t value) */
static const uint8_t FASTMEM[] = {
    0x89, 0x17,                   /* 0: mov [rdi], edx (the fast path, to be patched) */
    0x0f, 0x1f, 0x00,             /*    nop, room for a jump */
    0xc3,                         /* 5: ret */
    0x89, 0x16,                   /* 6: mov [rsi], edx (the slow path) */
    0xeb, 0xfb,                   /* 8: jmp 5 */
};
static uint8_t *volatile patch_site;
static volatile uint64_t seen_rip, seen_err;

static void on_fault(int sig, siginfo_t *info, void *ctx)
{
    fault_sig = sig;
    fault_addr = (uintptr_t)info->si_addr;
    ++fault_count;
    seen_rip = context_rip(ctx);
    seen_err = context_err(ctx);
    if (fault_count > 1000000)
        fault_mode = MODE_UNEXPECTED;
    if (fault_mode == MODE_BACKPATCH && seen_rip == (uint64_t)(uintptr_t)patch_site)
    {
        static const uint8_t JUMP[] = {0xe9, 1, 0, 0, 0}; /* jmp 6 */
        memcpy(patch_site, JUMP, sizeof(JUMP));
        return;
    }
    if (fault_mode == MODE_OPEN && protect(open_page[0], PAGE, true) >= 0 && protect(open_page[1], PAGE, true) >= 0)
        return;
    siglongjmp(recover, 1);
}

static bool unexpected(const char *where)
{
    say("  a fault %s: signal %d at %#lx, instruction %#lx\n", where, fault_sig, (unsigned long)fault_addr,
        (unsigned long)seen_rip);
    return false;
}

/* --------------------------------------------------------------- the tests */

static bool test_code(uint8_t *at)
{
    /* mov eax, 42; ret: in the first page and at the very end */
    static const uint8_t prog[] = {0xb8, 42, 0, 0, 0, 0xc3};
    uint8_t *const where[] = {at, at + CODE_SIZE - sizeof(prog)};
    if (sigsetjmp(recover, 1))
        return unexpected("running generated code");
    fault_mode = MODE_UNEXPECTED;
    for (int i = 0; i < 2; ++i)
    {
        memcpy(where[i], prog, sizeof(prog));
        if (((int (*)(void))(void *)where[i])() != 42)
            return false;
    }
    return true;
}

static bool test_mirrors(void)
{
    const double start = now_ms();
    for (size_t m = 0; m < MIRROR_COUNT; ++m)
        for (uint32_t p = 0; p < RAM_SIZE; p += PAGE)
        {
            const int rc = view_map(area + MIRRORS[m] + p, p, PAGE);
            if (rc)
            {
                say("  mapping %zu (%#x + %#x): %#x\n", m * (RAM_SIZE / PAGE) + p / PAGE, (unsigned)MIRRORS[m],
                    (unsigned)p, (unsigned)rc);
                return false;
            }
        }
    const double took = now_ms() - start;
    say("  %zu mappings in %.0f ms (%.1f us each)\n", MIRROR_COUNT * (RAM_SIZE / PAGE), took,
        took * 1000.0 / (double)(MIRROR_COUNT * (RAM_SIZE / PAGE)));
    if (sigsetjmp(recover, 1))
        return unexpected("reading the mirrors");
    fault_mode = MODE_UNEXPECTED;
    /* each page written at one address in turn, read at the others and in the data block */
    for (uint32_t p = 0; p < RAM_SIZE; p += PAGE)
    {
        const uint32_t want = 0xACE00000u + p / PAGE;
        *(volatile uint32_t *)(area + MIRRORS[(p / PAGE) % MIRROR_COUNT] + p + 64) = want;
        bool same = *(volatile uint32_t *)(data + p + 64) == want;
        for (size_t m = 0; m < MIRROR_COUNT; ++m)
            same = same && *(volatile uint32_t *)(area + MIRRORS[m] + p + 64) == want;
        if (!same)
        {
            say("  RAM %#x differs between its addresses\n", (unsigned)p);
            return false;
        }
    }
    return true;
}

static bool test_remap(void)
{
    uint8_t *const at = area + 0x10000000u; /* nothing else is there */
    if (sigsetjmp(recover, 1))
        return unexpected("reading a page mapped again");
    fault_mode = MODE_UNEXPECTED;
    const double start = now_ms();
    enum { TIMES = 2000 };
    for (uint32_t i = 0; i < TIMES; ++i)
    {
        const uint32_t p = (i * 37u % (RAM_SIZE / PAGE)) * PAGE;
        int rc = view_map(at, p, PAGE);
        const bool same = !rc && *(volatile uint32_t *)(at + 64) == 0xACE00000u + p / PAGE;
        if (!rc)
            rc = view_unmap(at, PAGE);
        if (rc || !same)
        {
            say("  time %u: %#x, %s\n", (unsigned)i, (unsigned)rc, same ? "the right bytes" : "other bytes");
            return false;
        }
    }
    say("  %d times, %.1f us each\n", TIMES, (now_ms() - start) * 1000.0 / TIMES);
    return true;
}

static bool backpatch_ok;

static void *test_backpatch(void *arg)
{
    const uint32_t value = (uint32_t)(uintptr_t)arg;
    uint8_t *const site = code + 0x100000 + (value & 0xff) * 64;
    uint32_t *const hole = (uint32_t *)(void *)(area + 0x10000000u); /* reserved, nothing mapped */
    volatile uint32_t *const slow = (volatile uint32_t *)(void *)(data + 0x2000);
    backpatch_ok = false;
    memcpy(site, FASTMEM, sizeof(FASTMEM));
    patch_site = site;
    fault_count = 0;
    if (sigsetjmp(recover, 1))
    {
        unexpected("the handler didn't know");
        say("  (the generated instruction is at %p)\n", (void *)site);
        return NULL;
    }
    fault_mode = MODE_BACKPATCH;
    void (*const write)(uint32_t *, uint32_t *, uint32_t) = (void (*)(uint32_t *, uint32_t *, uint32_t))(void *)site;
    write(hole, (uint32_t *)(uintptr_t)slow, value);
    const bool first = *slow == value;
    write(hole, (uint32_t *)(uintptr_t)slow, value + 1); /* patched: no fault now */
    say("  signal %d at %#lx, instruction %#lx, error code %#lx, %d fault(s)\n", fault_sig, (unsigned long)fault_addr,
        (unsigned long)seen_rip, (unsigned long)seen_err, fault_count);
    backpatch_ok = first && *slow == value + 1 && fault_count == 1 && (seen_err & 2) &&
                   fault_addr == (uintptr_t)hole;
    return NULL;
}

static bool test_compiled_page(void)
{
    const uint32_t p = 0x100000;
    uint8_t *const seen = area + p, *const own = data + p;
    open_page[0] = seen, open_page[1] = own;
    if (sigsetjmp(recover, 1))
        return unexpected("writing a read-only page");
    for (int through = 0; through < 2; ++through)
    {
        if (protect(seen, PAGE, false) < 0 || protect(own, PAGE, false) < 0)
        {
            say("  a page can't be made read-only\n");
            return false;
        }
        fault_count = 0;
        fault_mode = MODE_OPEN;
        *(volatile uint32_t *)((through ? own : seen) + 128) = 0x1234u + (uint32_t)through;
        if (fault_count != 1 || *(volatile uint32_t *)((through ? seen : own) + 128) != 0x1234u + (uint32_t)through)
        {
            say("  written through the %s: %d faults\n", through ? "data block" : "fastmem area", fault_count);
            return false;
        }
    }
    return true;
}

static bool test_fault_cost(void)
{
    enum { TIMES = 5000 };
    uint8_t *const seen = area + 0x100000;
    open_page[0] = open_page[1] = seen;
    if (sigsetjmp(recover, 1))
        return unexpected("timing faults");
    fault_count = 0;
    fault_mode = MODE_OPEN;
    const double start = now_ms();
    for (int i = 0; i < TIMES; ++i)
    {
        protect(seen, PAGE, false);
        *(volatile uint32_t *)(seen + 128) = (uint32_t)i;
    }
    say("  %d faults, %.1f us each (made read-only, written, opened)\n", fault_count,
        (now_ms() - start) * 1000.0 / TIMES);
    return fault_count == TIMES;
}

static void run_tests(void)
{
    say("\n1. The data block: %u MiB\n", DATA_SIZE / MIB);
    if (!result(data_alloc(), "the data block allocated"))
        return;

    say("\n2. The recompilers' code: %u MiB\n", CODE_SIZE / MIB);
    code = code_alloc((uintptr_t)&run_tests);
    const int64_t away = code ? (int64_t)((uintptr_t)code - (uintptr_t)&run_tests) : 0;
    say("  near this code (%p): %p\n", (void *)run_tests, (void *)code);
#if defined(__PROSPERO__) /* a PC's mmap goes where it likes */
    result(code && away > -(int64_t)(GIB4 / 2) && away < (int64_t)(GIB4 / 2 - CODE_SIZE),
           "code memory within 2 GiB of the app's code (else its calls need a longer form)");
#else
    (void)away;
#endif
    if (!code)
    {
        code = code_alloc(0);
        say("  anywhere: %p\n", (void *)code);
    }
    if (!result(code && test_code(code), "code written and run, at its start and its end"))
        return;

    say("\n3. The fastmem area: 4 GiB\n");
    if (!result(area_reserve(), "4 GiB reserved, with the data block and the code held"))
        return;
#if defined(__PROSPERO__)
    result((uintptr_t)area >= AREA_HINT || (uintptr_t)area + GIB4 <= 0x200000000ull, "clear of the GPU's window");
#endif

    say("\n4. The EE's %u MiB at its five addresses, a 16 KiB page at a time\n", RAM_SIZE / MIB);
    if (!result(test_mirrors(), "every page mapped five times, the same bytes at each"))
        return;

    say("\n5. A page mapped, taken away and mapped elsewhere\n");
    result(test_remap(), "the right bytes each time, the addresses reserved again");

    say("\n6. Fastmem's fault, patched by the handler\n");
    test_backpatch((void *)(uintptr_t)0x5a01u);
    result(backpatch_ok, "generated code's write caught, patched and carried on (main thread)");
    pthread_t thread;
    backpatch_ok = false;
    if (pthread_create(&thread, NULL, test_backpatch, (void *)(uintptr_t)0x5a02u) == 0)
        pthread_join(thread, NULL);
    result(backpatch_ok, "the same on another thread");

    say("\n7. A compiled page, read-only\n");
    if (!result(test_compiled_page(), "a write faults once at either address, then goes in"))
        return;

    say("\n8. What a fault costs\n");
    result(test_fault_cost(), "every write faulted once");
}

int pcsx2x6_probe_run(const char *log_path, int to_stdout)
{
    passed = failed = 0;
    quiet = !to_stdout;
    mkdir(LOG_DIR, 0777);
    log_file = fopen(log_path, "w");
    say("pcsx2x6-probe: what PCSX2X6's memory needs of the PS5 (SystemStation, docs/SYSTEM246.md)\n");
#if defined(__PROSPERO__)
    int64_t start = 0;
    size_t largest = 0;
    const size_t total = sceKernelGetDirectMemorySize();
    const int rc = sceKernelAvailableDirectMemorySize(0, (int64_t)total, 0x200000, &start, &largest);
    say("direct memory: %zu MiB, the largest free piece %zu MiB (%#x)\n", total / MIB, largest / MIB, (unsigned)rc);
#endif

    struct sigaction sa, old_segv, old_bus;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = on_fault;
    sa.sa_flags = SA_SIGINFO | SA_NODEFER;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, &old_segv);
    sigaction(SIGBUS, &sa, &old_bus);
    run_tests();
    sigaction(SIGSEGV, &old_segv, NULL);
    sigaction(SIGBUS, &old_bus, NULL);
    all_free();

    say("\n%d passed, %d failed. This report: %s\n", passed, failed, log_path);
    if (log_file)
        fclose(log_file), log_file = NULL;
    return failed;
}

#if !defined(PCSX2X6_PROBE_IN_APP)
int main(void)
{
    return pcsx2x6_probe_run(LOG_PATH, 1) ? 1 : 0;
}
#endif
