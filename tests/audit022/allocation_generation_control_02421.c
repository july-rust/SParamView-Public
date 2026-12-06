#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <malloc/malloc.h>
#include <mach/mach.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_ZONES 128u
#define TARGETS 3u
#define RETAINED_SIZE 131072u
#define RELEASED_SIZE 262144u
#define GENERATION_SIZE 65536u
#define MAX_REUSE_ATTEMPTS 256u

typedef struct {
    vm_address_t address;
    malloc_zone_t *zone;
    kern_return_t status;
    uint64_t ranges;
    uint64_t bytes;
} ZoneInfo;

typedef struct {
    uint64_t total_ranges;
    uint64_t total_bytes;
    uint64_t hits[TARGETS];
    uint64_t sizes[TARGETS];
    uint64_t zone_index[TARGETS];
    int overflow;
} Scan;

typedef struct {
    Scan *scan;
    unsigned zone_index;
} RecorderContext;

static ZoneInfo g_zones[MAX_ZONES];
static unsigned g_zone_count;
static uintptr_t g_targets[TARGETS];

__attribute__((noinline, used))
void *retained_marker(void) {
    void *p = malloc(RETAINED_SIZE);
    if (!p) _exit(81);
    memset(p, 0x41, RETAINED_SIZE);
    return p;
}

__attribute__((noinline, used))
void retained_release(void *p) {
    free(p);
}

__attribute__((noinline, used))
void *released_marker(void) {
    void *p = malloc(RELEASED_SIZE);
    if (!p) _exit(82);
    memset(p, 0x42, RELEASED_SIZE);
    return p;
}

__attribute__((noinline, used))
void released_release(void *p) {
    free(p);
}

__attribute__((noinline, used))
void *generation1_marker(void) {
    void *p = malloc(GENERATION_SIZE);
    if (!p) _exit(83);
    memset(p, 0x51, GENERATION_SIZE);
    return p;
}

__attribute__((noinline, used))
void generation1_release(void *p) {
    free(p);
}

__attribute__((noinline, used))
void *generation2_marker(void) {
    void *p = malloc(GENERATION_SIZE);
    if (!p) _exit(84);
    memset(p, 0x52, GENERATION_SIZE);
    return p;
}

__attribute__((noinline, used))
void generation2_release(void *p) {
    free(p);
}

__attribute__((noinline, used))
void generation2_reject(void *p) {
    free(p);
}

static kern_return_t local_reader(task_t task,
                                  vm_address_t remote_address,
                                  vm_size_t size,
                                  void **local_memory) {
    (void)task;
    (void)size;
    *local_memory = (void *)(uintptr_t)remote_address;
    return KERN_SUCCESS;
}

static void record_ranges(task_t task,
                          void *context,
                          unsigned type,
                          vm_range_t *ranges,
                          unsigned count) {
    (void)task;
    if (!(type & MALLOC_PTR_IN_USE_RANGE_TYPE)) return;
    RecorderContext *rc = (RecorderContext *)context;
    ZoneInfo *zone = &g_zones[rc->zone_index];
    Scan *scan = rc->scan;

    for (unsigned i = 0; i < count; ++i) {
        if (UINT64_MAX - scan->total_bytes < ranges[i].size ||
            UINT64_MAX - zone->bytes < ranges[i].size ||
            scan->total_ranges == UINT64_MAX ||
            zone->ranges == UINT64_MAX) {
            scan->overflow = 1;
            continue;
        }
        ++scan->total_ranges;
        scan->total_bytes += ranges[i].size;
        ++zone->ranges;
        zone->bytes += ranges[i].size;

        for (unsigned t = 0; t < TARGETS; ++t) {
            if ((uintptr_t)ranges[i].address == g_targets[t]) {
                ++scan->hits[t];
                scan->sizes[t] = ranges[i].size;
                scan->zone_index[t] = rc->zone_index;
            }
        }
    }
}

static int initialize_zones(void) {
    vm_address_t *addresses = NULL;
    unsigned count = 0;
    kern_return_t kr = malloc_get_all_zones(
        mach_task_self(), local_reader, &addresses, &count);
    if (kr != KERN_SUCCESS || !addresses || count == 0 || count > MAX_ZONES)
        return 0;

    g_zone_count = count;
    for (unsigned i = 0; i < count; ++i) {
        g_zones[i].address = addresses[i];
        g_zones[i].zone = (malloc_zone_t *)(uintptr_t)addresses[i];
        g_zones[i].status = KERN_FAILURE;
        if (!g_zones[i].zone ||
            !g_zones[i].zone->introspect ||
            !g_zones[i].zone->introspect->enumerator)
            return 0;
    }
    return 1;
}

static int enumerate_live(Scan *scan) {
    memset(scan, 0, sizeof(*scan));
    for (unsigned i = 0; i < g_zone_count; ++i) {
        g_zones[i].ranges = 0;
        g_zones[i].bytes = 0;
        g_zones[i].status = KERN_FAILURE;
        RecorderContext rc = { scan, i };
        kern_return_t kr = g_zones[i].zone->introspect->enumerator(
            mach_task_self(),
            &rc,
            MALLOC_PTR_IN_USE_RANGE_TYPE,
            g_zones[i].address,
            local_reader,
            record_ranges);
        g_zones[i].status = kr;
        if (kr != KERN_SUCCESS) return 0;
    }
    return !scan->overflow;
}

static size_t append_text(char *buffer, size_t used, const char *text) {
    while (*text) buffer[used++] = *text++;
    return used;
}

static size_t append_u64(char *buffer, size_t used, uint64_t value) {
    char reverse[32];
    size_t count = 0;
    do {
        reverse[count++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value && count < sizeof(reverse));
    while (count) buffer[used++] = reverse[--count];
    return used;
}

static size_t append_hex(char *buffer, size_t used, uint64_t value) {
    static const char digits[] = "0123456789abcdef";
    char reverse[16];
    size_t count = 0;
    do {
        reverse[count++] = digits[value & 0xfu];
        value >>= 4u;
    } while (value && count < sizeof(reverse));
    used = append_text(buffer, used, "0x");
    while (count) buffer[used++] = reverse[--count];
    return used;
}

static void write_all(const char *buffer, size_t length) {
    size_t offset = 0;
    while (offset < length) {
        ssize_t n = write(STDOUT_FILENO, buffer + offset, length - offset);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) _exit(85);
        offset += (size_t)n;
    }
}

static void emit_marker(const char *name,
                       uintptr_t address,
                       uint64_t requested,
                       size_t usable) {
    char line[256];
    size_t n = 0;
    n = append_text(line, n, "M|");
    n = append_text(line, n, name);
    n = append_text(line, n, "|");
    n = append_hex(line, n, address);
    n = append_text(line, n, "|");
    n = append_u64(line, n, requested);
    n = append_text(line, n, "|");
    n = append_u64(line, n, (uint64_t)usable);
    line[n++] = '\n';
    write_all(line, n);
}

static void emit_reuse(unsigned attempts) {
    char line[96];
    size_t n = 0;
    n = append_text(line, n, "R|");
    n = append_u64(line, n, attempts);
    line[n++] = '\n';
    write_all(line, n);
}

static void emit_snapshot(const char *phase, const Scan *scan) {
    char line[512];
    size_t n = 0;
    n = append_text(line, n, "S|");
    n = append_text(line, n, phase);
    const uint64_t values[] = {
        scan->total_ranges, scan->total_bytes,
        scan->hits[0], scan->sizes[0], scan->zone_index[0],
        scan->hits[1], scan->sizes[1], scan->zone_index[1],
        scan->hits[2], scan->sizes[2], scan->zone_index[2],
        g_zone_count
    };
    for (unsigned i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        line[n++] = '|';
        n = append_u64(line, n, values[i]);
    }
    line[n++] = '\n';
    write_all(line, n);

    for (unsigned i = 0; i < g_zone_count; ++i) {
        n = 0;
        n = append_text(line, n, "Z|");
        n = append_text(line, n, phase);
        line[n++] = '|';
        n = append_u64(line, n, i);
        line[n++] = '|';
        n = append_hex(line, n, g_zones[i].address);
        line[n++] = '|';
        n = append_u64(line, n, (uint64_t)g_zones[i].status);
        line[n++] = '|';
        n = append_u64(line, n, g_zones[i].ranges);
        line[n++] = '|';
        n = append_u64(line, n, g_zones[i].bytes);
        line[n++] = '\n';
        write_all(line, n);
    }
}

static void emit_ready(const char *phase) {
    char line[64];
    size_t n = 0;
    n = append_text(line, n, "READY|");
    n = append_text(line, n, phase);
    line[n++] = '\n';
    write_all(line, n);
}

static int wait_for_ack(void) {
    char byte = 0;
    for (;;) {
        ssize_t n = read(STDIN_FILENO, &byte, 1);
        if (n < 0 && errno == EINTR) continue;
        return n == 1 && byte == '1';
    }
}

int main(void) {
    if (!initialize_zones()) _exit(86);

    void *retained = retained_marker();
    void *generation1 = generation1_marker();
    uintptr_t generation_address = (uintptr_t)generation1;
    generation1_release(generation1);

    void *generation2 = NULL;
    unsigned attempts = 0;
    for (unsigned i = 1; i <= MAX_REUSE_ATTEMPTS; ++i) {
        void *candidate = generation2_marker();
        attempts = i;
        if ((uintptr_t)candidate == generation_address) {
            generation2 = candidate;
            break;
        }
        generation2_reject(candidate);
    }

    if (!generation2) {
        char line[64];
        size_t n = 0;
        n = append_text(line, n, "NO_REUSE|");
        n = append_u64(line, n, attempts);
        line[n++] = '\n';
        write_all(line, n);
        return 31;
    }

    void *released = released_marker();
    released_release(released);

    g_targets[0] = (uintptr_t)retained;
    g_targets[1] = (uintptr_t)released;
    g_targets[2] = generation_address;

    if (g_targets[0] == g_targets[1] ||
        g_targets[0] == g_targets[2] ||
        g_targets[1] == g_targets[2])
        _exit(87);

    Scan first;
    if (!enumerate_live(&first)) _exit(88);

    emit_marker("retained", g_targets[0], RETAINED_SIZE, malloc_size(retained));
    emit_marker("released", g_targets[1], RELEASED_SIZE, 0);
    emit_marker("generation", g_targets[2], GENERATION_SIZE, malloc_size(generation2));
    emit_reuse(attempts);
    emit_snapshot("first", &first);
    emit_ready("first");

    if (!wait_for_ack()) _exit(89);

    retained_release(retained);
    generation2_release(generation2);

    Scan final;
    if (!enumerate_live(&final)) _exit(90);
    emit_snapshot("final", &final);
    emit_ready("final");

    if (!wait_for_ack()) _exit(91);
    return 0;
}
