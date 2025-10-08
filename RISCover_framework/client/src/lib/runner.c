#define _GNU_SOURCE
// strsignal
#include <string.h>
// itimer
#include <time.h>
// sigset
#include <signal.h>
#undef _GNU_SOURCE

#include <stdlib.h>

#include "runner.h"
#include "util.h"
#include "maps.h"
#include "rng.h"
#include "fuzzing_value_map.h"

extern struct regs regs;

int global_signum;
uint64_t global_si_addr = 0;
uint64_t global_si_pc = 0;
int global_si_code = 0;

// TODO: think of moving these to a fixed location
// and then using li and shift to get address
// currently it seems like auipc with store can kill us and write into
// stored regs
// also think of having one set of saved registers we restore after running
// but that would need to tell the compiler to push everything on the stack before we go into runner
// but that should work with globbers all
struct regs regs_result;
struct regs regs_restore;
#ifdef META
struct meta meta_pre;
struct meta meta_post;
#endif

int runner_running = 0;
int runner_tests_running = 1;
int exception_stack_count = 0;
int signal_handled = 0;

timer_t timerid;
struct itimerspec its = {
                        // After how many ms to interrupt
    .it_value.tv_nsec = 20*1000000
};
struct itimerspec its_pause;

#if defined(GDB)
#define SET_ALARM() ;
#define UNSET_ALARM() ;
#else
#define SET_ALARM() timer_settime(timerid, 0, &its, NULL)
#define UNSET_ALARM() timer_settime(timerid, 0, &its_pause, NULL)
#endif

void runner();
void runner_code_start();
void runner_code_end();

uint32_t* runner_code_start_rw;

struct sigaction sa_catch_all;
struct sigaction sa_ignore;
sigset_t blocked_sigs_during_handling;
sigset_t all_signals;
void sig_handler(int signum, siginfo_t *info, void *context) {
    INCLUDE_REG_MACROS();

    #if defined(__riscv)
    // Restore thread pointer
    asm volatile(
        "la a5, regs_restore\n\t"
        "LD_TP"
    ::: "a5");
    #endif

    exception_stack_count++;

    mcontext_t* mcontext = &((ucontext_t *)context)->uc_mcontext;

    // Copy over pc
    #if defined(__riscv)
    global_si_pc = mcontext->__gregs[0];
    #elif defined(__aarch64__)
    global_si_pc = mcontext->pc;
    #endif

    if (!runner_running || exception_stack_count > 1) {
        printf("\n");
        print_proc_self_maps();
        printf("\n");
        printf("Catched a signal that doesn't come from the instr seq:\n");
        printf("%d, %s, si_addr: %p, si_pc: %lx\n", signum, strsignal(signum), info->si_addr, global_si_pc);
        printf("runner_running: %d, exception_stack_count: %d\n", runner_running, exception_stack_count);
        printf("You most likely used the client compiled with VECTOR support on a non-vector machine. Or reading meta instructions are sigilling. Disassemble the client and check the si_addr or si_pc.\n");
        exit(EXIT_FAILURE);
        // TODO: reraise here
        /* signal(signum, SIG_DFL); */
        /* raise(signum); */
    }

    #if defined(__riscv)
    // Not sure why this is only needed on riscv. Probably a kernel diff.
    // NOTE: this changes meta but otherwise we can't debug
    // we could make this VERBOSE only
    sigprocmask(SIG_UNBLOCK, &all_signals, NULL);
    #endif

    #ifdef META
    SAVE_META(meta_post);
    #endif

    if (signum != SIGALRM) {
        UNSET_ALARM();
    }

    #if defined(__riscv) && defined(VECTOR)
    // Vector state is not saved by kernel
    SAVE_STATE_VECTOR(regs_result);
    #endif

    global_signum = signum;
    global_si_addr = (uint64_t)info->si_addr;
    global_si_code = (uint64_t)info->si_code;

    // Copy over gp and fp state captured by kernel
    #if defined(__riscv)
    memcpy(&regs_result.gp, &mcontext->__gregs[1], sizeof(regs_result.gp));
    #ifdef FLOATS
    memcpy(&regs_result.fp, &mcontext->__fpregs.__d.__f, sizeof(regs_result.fp));
    regs_result.fcsr = mcontext->__fpregs.__d.__fcsr;
    #endif
    #elif defined(__aarch64__)
    memcpy(&regs_result.gp.x0, &mcontext->regs, sizeof(regs_result.gp)-sizeof(regs_result.gp.sp));
    memcpy(&regs_result.gp.sp, &mcontext->sp, sizeof(regs_result.gp.sp));
    // On apple, bit 0x1000 is always set here
    // Seems to be related to SPSR_EL2, Saved Program Status Register
    // Just zero it out
    // TODO(now): pstate
    regs_result.pstate = mcontext->pstate & ~0x1000 & ~0x1000000;

    #if defined(FLOATS) || defined(VECTOR)
    regs_result.fpsr = ((freg*)mcontext->__reserved)[1];
    #endif

    #ifdef FLOATS
    // TODO: doest his vary between kernels?
    // is there a better way?
    for (unsigned i = 0; i < sizeof(regs_result.fp)/sizeof(regs_result.fp.d0); i++) {
        ((freg*)&regs_result.fp)[i] = ((freg*)mcontext->__reserved)[2+2*i];
    }
    #endif

    #ifdef VECTOR
    memcpy(&regs_result.vec, &((vv*)mcontext->__reserved)[1], sizeof(regs_result.vec));
    #endif

    // TODO: what are the first 8 bytes?
    /* print_hexbuf(&mcontext->__reserved, 1024); */
    #endif

    // TODO: refactor this change in the UI?
    // maybe rename to pc_offset?
    // TODO: ok, this isnt great. We want the absolute num.
    // Maybe report at start to server where beginning is?
    // we want both versions in optimal case
    /* global_si_pc -= (uint64_t)&runner_code_start; */

    #ifdef VERBOSE
    printf("child signal handler: %d, %s, si_addr: %lx, si_pc: %lx\n", signum, strsignal(signum), global_si_addr, global_si_pc);
    #endif

    // Discard potentially thrown alarm
    if (sigaction(SIGALRM, &sa_ignore, NULL) == -1) {
        perror("signal");
        exit(1);
    }
    if (sigaction(SIGALRM, &sa_catch_all, NULL) == -1) {
        perror("signal");
        exit(1);
    }

    // Unblock
    sigprocmask(SIG_UNBLOCK, &blocked_sigs_during_handling, NULL);

    signal_handled = 1;
    asm volatile(
        "RESTORE_STATE regs_restore\n"
        "ret");
}

// NOTE: this is set in main
static void* runner_code_start_page_aligned;

/*****************************************************************************/

void clear_cache_wrapper(void* start, void* end) {
    #if defined(__riscv)
    (void)start;
    (void)end;
    // NOTE: can't use __builtin___clear_cache because it uses vdso
    asm volatile("fence.i");
    #elif defined(__aarch64__)
    __builtin___clear_cache (start, end);
    #endif
}

void modify_code(const uint32_t* instr_seq, unsigned n) {
    memcpy(runner_code_start_rw, instr_seq, sizeof(*instr_seq)*n);
    // Reset the remaining instructions to a nop
    for (int i = n; i < MAX_SEQ_LEN; i++) {
        runner_code_start_rw[i] = NOP_32;
    }

    clear_cache_wrapper(runner_code_start, runner_code_end);
}

struct result run_with_instr_seq_no_check_mem(const uint32_t* instr, unsigned n, struct mapping* mappings, unsigned mappings_n) {
#if defined(__riscv)
    asm volatile("nop" ::: REGS_FP, REGS_VECTOR);
    uint32_t fcsr;
    asm volatile ("frcsr %0" : "=r"(fcsr));
    #elif defined(__aarch64__)
    // Make sure that fp and vec regs are saved by the compiler because we clobber those
    asm volatile("nop" ::: REGS_FP, REGS_VECTOR);
    uint32_t fpsr;
    asm volatile("mrs %0, fpsr" : "=r"(fpsr));
    #endif

    if (n > MAX_SEQ_LEN) {
        printf("Max sequence length supported is %d. You tried %d. Increase the maximum length.\n", MAX_SEQ_LEN, n);
        exit(1);
    }

    modify_code(instr, n);
    load_memory_mappings(mappings, mappings_n);

    signal_handled = 0;
    runner_running = 1;
    exception_stack_count = 0;
    SET_ALARM();
    runner();
    if (!signal_handled) {
        UNSET_ALARM();
        global_signum = 0;
    }
    runner_running = 0;

    struct result r = {
            .signum = global_signum,
            .si_addrr = global_si_addr,
            .si_code = global_si_code,
            .si_pc = global_si_pc,
            #ifdef META
            .meta = {
                .cycle = meta_post.cycle-meta_pre.cycle,
                #if defined(__riscv)
                .instret = meta_post.instret-meta_pre.instret
                #endif
            }
            #endif
            #ifdef CHECK_MEM
            .n_mem_changes = 0,
            .mem_changes = 0,
            #endif
    };
    #if defined(__riscv)
    regs_result.gp.a5 = 0;
    #elif defined(__aarch64__)
    regs_result.gp.x1 = 0;
    #endif
    memcpy(&r.regs_result, &regs_result, sizeof(regs_result));

    // Restore non-clobbering regs
    #if defined(__riscv)
    asm volatile ("fscsr %0" :: "r"(fcsr));
    #elif defined(__aarch64__)
    asm volatile("msr fpsr, %0" :: "r"(fpsr));
    #endif

    return r;
}

struct result run_with_instr_seq_no_check_mem_extra_mappings(const uint32_t* instr, unsigned n, struct mapping* mappings, unsigned mappings_n, struct mapping* extra_mappings, unsigned extra_mappings_n) {
    load_memory_mappings(extra_mappings, extra_mappings_n);
    return run_with_instr_seq_no_check_mem(instr, n, mappings, mappings_n);
}

#ifdef CHECK_MEM
int gen_random_prot(uint64_t target) {
    int prot = 0;

    shared_rng rng;
    rng_init(&rng, target);
    int x = rng_randint(&rng, 0, 7);

    // We don't randomize prot completely on ARM
    // because otherwise we get a lot of false positives
    // because of loads or stores cross non-accessible
    // page boundaries.
    // RISC-V kernels don't like WX.
    prot |= PROT_READ;
    if (x & 0x2) {
        prot |= PROT_WRITE;
    }
    if (x & 0x4) {
        prot |= PROT_EXEC;
    }

    return prot;
}
#endif

struct result run_with_instr_seq(const uint32_t* instr, unsigned n, struct mapping* mappings, unsigned mappings_n) {
    struct result r = run_with_instr_seq_no_check_mem(instr, n, mappings, mappings_n);

#ifdef CHECK_MEM
    struct mapping auto_mappings[CHECK_MEM_MAX_TRIES];
    unsigned auto_mappings_n=0;

  #ifdef AUTO_MAP_MEM
    // Try to map pages until there is no segfault or max tries is reached
    if (r.signum == SIGSEGV || r.signum == SIGBUS) {
        struct result tmp_result = r;
        do {
            uint64_t target = (tmp_result.si_addrr & ~(page_size-1));

            // TODO(now): I think high addresses are also an issue because we cant map those
            // like that we have a lot of segfaults
            // can we fix that? maybe provide more lower pointers?
            #ifdef VERBOSE
            printf("trying to map at: %lx\n", target);
            #endif

            // Apple M2 and some RISC-V cores/kernels don't like mapping there
            if (target < 0x10000) {
                #ifdef VERBOSE
                printf("not mapping because too low\n");
                #endif
                break;
            }

            // Non-apple and some RISC-V devices dont like bigger vaddresses
            if (target >= 1ul<<38) {
                #ifdef VERBOSE
                printf("not mapping because too big\n");
                #endif
                break;
            }

            if (check_page_mapped((void*)target)) {
                #ifdef VERBOSE
                printf("msync failed\n");
                print_proc_self_maps();
                #endif
                break;
            }

            // NOTE: If we get weird errors here at some point because
            // mappings are not possible add failable logic into setup_memory_mapping.
            // Before we had mmap and if it failed we breaked here.

            struct mapping new_mapping;

            new_mapping.start = target;
            new_mapping.n = page_size;
        #ifndef AUTO_MAP_MEM_RW_PROT
            new_mapping.prot = gen_random_prot(target);
            #ifdef VERBOSE
            printf("Using random PROT: %x\n", new_mapping.prot);
            #endif
        #else
            new_mapping.prot = PROT_WRITE|PROT_READ;
        #endif
            // So its auto malloced
            new_mapping.val = 0;
            setup_memory_mapping(&new_mapping);

            // Fill page with random content
            shared_rng tmp_rng;
            rng_init(&tmp_rng, target);
            for (unsigned a=0; a<new_mapping.n/sizeof(uint64_t); a++) {
                ((uint64_t*)new_mapping.val)[a] = fuzzing_value_any_val(&tmp_rng);
            }

            int insert_at = auto_mappings_n;

            // NOTE: this code is commented out because we actually want to
            // see non-determinism in the emmited exceptions/mappings
            /* // Keep the regions sorted */
            /* while (insert_at > 0) { */
            /*     if (auto_mappings[insert_at-1].start < target) { */
            /*         break; */
            /*     } */
            /*     auto_mappings[insert_at] = auto_mappings[insert_at-1]; */
            /*     insert_at--; */
            /* } */

            auto_mappings[insert_at] = new_mapping;
            auto_mappings_n++;

            tmp_result = run_with_instr_seq_no_check_mem_extra_mappings(instr, n, mappings, mappings_n, auto_mappings, auto_mappings_n);
        } while ((tmp_result.signum == SIGSEGV || tmp_result.signum == SIGBUS) && auto_mappings_n < CHECK_MEM_MAX_TRIES);
    }
#endif /* AUTO_MAP_MEM */

    // Run the sequence one more time
    r = run_with_instr_seq_no_check_mem_extra_mappings(instr, n, mappings, mappings_n, auto_mappings, auto_mappings_n);
    // TODO: use linked list or something like that instead?
    // TODO: move the array to the struct?
    // we tested it. Seemed to be a bit slower (19.5k vs 20.5k instr/s). Probably because tmp_results is
    // is copied once above. So for now stay with malloc

    // TODO: rewrite to use 8-byte chunks?

    // Check memory mappings for changes
    int end_logging = 0;
    int range_started = 0;
    uint64_t range_start = 0;
    struct mapping* mapping = 0;
    uint8_t* cur_val = 0;
    int cur_val_i = 0;
    for (unsigned m = 0; m < mappings_n+auto_mappings_n; m++) {
        if (end_logging) {
            break;
        }
        if (m < mappings_n) {
            mapping = &mappings[m];
        } else {
            mapping = &auto_mappings[m-mappings_n];
        }
        for (unsigned i=0; i<mapping->n; i++) {
            if (mapping->rw_mapping[i] != mapping->val[i]) {
                if (!range_started) {
                    range_started = 1;
                    range_start = mapping->start+i;
                    cur_val = malloc(CHECK_MEM_CUT_AT);
                    assert(cur_val);
                    cur_val_i = 0;
                }
                if (cur_val_i < CHECK_MEM_CUT_AT) {
                    cur_val[cur_val_i++] = mapping->rw_mapping[i];
                }
            } else {
                if (range_started) {
                    struct mem_change mem_change = {
                        .start = range_start,
                        /* .n = (mapping->start+i)-range_start, */
                        .n = cur_val_i,
                        .val = cur_val,
                    };
                    assert(r.n_mem_changes < CHECK_MEM_MAX_NUMBER_MEM_CHANGES);
                    // Allocate here so that we don't waste allocations if no change is recorderd
                    if (!r.mem_changes) {
                        r.mem_changes = malloc(CHECK_MEM_MAX_NUMBER_MEM_CHANGES*sizeof(*r.mem_changes));
                        assert(r.mem_changes);
                    }
                    r.mem_changes[r.n_mem_changes++] = mem_change;
                    range_started = 0;

                    if (r.n_mem_changes >= CHECK_MEM_MAX_NUMBER_MEM_CHANGES) {
                        end_logging = 1;
                        break;
                    }
                }
            }
        }
    }
    if (range_started && !end_logging) {
        struct mem_change mem_change = {
            .start = range_start,
            /* .n = (mapping->start+mapping->n)-range_start, */
            .n = cur_val_i,
            .val = cur_val,
        };
        assert(r.n_mem_changes < CHECK_MEM_MAX_NUMBER_MEM_CHANGES);
        // Allocate here so that we don't waste allocations if no change is recorderd
        if (!r.mem_changes) {
            r.mem_changes = malloc(CHECK_MEM_MAX_NUMBER_MEM_CHANGES*sizeof(*r.mem_changes));
            assert(r.mem_changes);
        }
        r.mem_changes[r.n_mem_changes++] = mem_change;
        range_started = 0;
    }

    // Unmap the auto mappings
    free_memory_mappings(auto_mappings, auto_mappings_n);

#endif /* CHECK_MEM */
    return r;
}

unsigned run_with_instr_seq_full_seq(const uint32_t* instr, unsigned l, struct mapping* mappings, unsigned mappings_n, struct result* results) {
    for (unsigned n = 0; n < l; n++) {
        struct result r = run_with_instr_seq(instr, n+1, mappings, mappings_n);
        results[n] = r;
        if (r.signum != 0) {
            // Don't break here because that will not increment.
            return n+1;
        }
    }
    // Full sequence ran.
    return l;
}

// Has to be called when run_with_instr_seq has been used.
// run_with_instr_seq_no_check_mem does not populate the struct so no call to free_result is needed.
void free_result(struct result* r) {
#ifdef CHECK_MEM
    for (int i = 0; i < r->n_mem_changes; i++) {
        free(r->mem_changes[i].val);
    }

    if (r->mem_changes) {
        free(r->mem_changes);
    }
#else
    (void)r;
#endif /* CHECK_MEM */
}

struct result run_with_instr(const uint32_t instr) {
    return run_with_instr_seq(&instr, 1, 0, 0);
}

void clean_memory_mappings() {
    // Unmap vdso since that introduces diffs between kernels if we read from there
    // also comes from shifting, same as stack
    unmap_section("[vdso]");
    unmap_section("[vvar]");
    unmap_section("[vdso_data]");

    // Unmap weird qemu-only section
    unmap_section("---p");
}

void runner_init() {
    // Set up a duplicate memory mapping for the runner page
    struct mapping runner_mapping;
    runner_code_start_page_aligned = (void*)(((size_t)runner_code_start) & (~(page_size-1)));
    void* runner_code_end_page_aligned = (void*)(((size_t)runner_code_end + page_size + 1) & (~(page_size-1)));
    runner_mapping.start = (uint64_t)runner_code_start_page_aligned;
    runner_mapping.n = runner_code_end_page_aligned-runner_code_start_page_aligned;
    runner_mapping.prot = PROT_EXEC|PROT_READ;

    // Save the original code temporarily
    runner_mapping.val = malloc(runner_mapping.n);
    assert(runner_mapping.val != 0);
    memcpy(runner_mapping.val, runner_code_start_page_aligned, runner_mapping.n);
    int res = munmap(runner_code_start_page_aligned, runner_mapping.n);
    if (res != 0) {
        perror("Couldn't unmap runner code for remapping.");
        exit(EXIT_FAILURE);
    }

    // Setup the duplicated mapping and save it for later use
    setup_memory_mapping(&runner_mapping);
    runner_code_start_rw = (uint32_t*)(runner_mapping.rw_mapping+((void*)runner_code_start-runner_code_start_page_aligned));

    // Load the memory mapping with the original content and discard it
    load_memory_mapping(&runner_mapping);
    free(runner_mapping.val);
    clear_cache_wrapper(runner_code_start_page_aligned, runner_code_end_page_aligned);

    // make sure code is 4-byte aligned
    assert((uint64_t)runner_code_start % 4 == 0);

    stack_t ss;
    #define ALT_STACK_SIZE 16384
    assert(SIGSTKSZ <= ALT_STACK_SIZE);
    static_assert(ALT_STACK_SIZE >= page_size, "alt stack should have maximum of all page sizes");
    check_and_map_with_additional_flags((void*)ALT_STACK_ADDR, ALT_STACK_SIZE, PROT_READ|PROT_WRITE, MAP_STACK);
    ss.ss_sp = (void*)ALT_STACK_ADDR;
    ss.ss_size = ALT_STACK_SIZE;
    ss.ss_flags = 0;
    if (sigaltstack(&ss, NULL) == -1) {
        perror("sigaltstack");
        exit(EXIT_FAILURE);
    }

    // Block alarm in signal handler
    sigemptyset(&blocked_sigs_during_handling);
    sigaddset(&blocked_sigs_during_handling, SIGALRM);
    sa_catch_all.sa_mask = blocked_sigs_during_handling;

    sigemptyset(&all_signals);
    sigaddset(&all_signals, SIGALRM);
    sigaddset(&all_signals, SIGILL);
    sigaddset(&all_signals, SIGSEGV);
    sigaddset(&all_signals, SIGTRAP);
    sigaddset(&all_signals, SIGBUS);
    sigaddset(&all_signals, SIGSYS);
    sigaddset(&all_signals, SIGFPE);

    sa_catch_all.sa_sigaction = (void *)sig_handler;
    sa_catch_all.sa_flags = SA_SIGINFO | SA_NODEFER | SA_ONSTACK;

    if (sigaction(SIGILL, &sa_catch_all, NULL) == -1) {
        perror("signal");
        exit(1);
    }
    if (sigaction(SIGSEGV, &sa_catch_all, NULL) == -1) {
        perror("signal");
        exit(1);
    }
    if (sigaction(SIGALRM, &sa_catch_all, NULL) == -1) {
        perror("signal");
        exit(1);
    }
    if (sigaction(SIGTRAP, &sa_catch_all, NULL) == -1) {
        perror("signal");
        exit(1);
    }
    if (sigaction(SIGBUS, &sa_catch_all, NULL) == -1) {
        perror("signal");
        exit(1);
    }
    if (sigaction(SIGSYS, &sa_catch_all, NULL) == -1) {
        perror("signal");
        exit(1);
    }
    if (sigaction(SIGFPE, &sa_catch_all, NULL) == -1) {
        perror("signal");
        exit(1);
    }

    // Setup ignore handler for alarm
    sa_ignore.sa_handler = SIG_IGN;
    sa_ignore.sa_flags = 0;
    sigemptyset(&sa_ignore.sa_mask);

    if (timer_create(CLOCK_PROCESS_CPUTIME_ID, NULL, &timerid) == -1) {
        perror("timer_create");
        exit(1);
    }

#if defined(__riscv)
    assert(strcmp(get_abi_name(getregindex(gp.ra)), "ra") == 0);
    assert(strcmp(get_abi_name(getregindex(gp.t6)), "t6") == 0);
    assert(strcmp(get_abi_name(getregindex(gp.a5)), "a5") == 0);
  #ifdef FLOATS
    assert(strcmp(get_abi_name(getabiindex(fcsr)), "fcsr") == 0);
    assert(strcmp(get_abi_name(getabiindex_float(f0)), "ft0") == 0);
  #endif
#elif defined(__aarch64__)
    assert(strcmp(get_abi_name(getregindex(gp.x0)), "x0") == 0);
    assert(strcmp(get_abi_name(getregindex(gp.x8)), "x8") == 0);
    assert(strcmp(get_abi_name(getregindex(gp.x30)), "x30") == 0);
    assert(strcmp(get_abi_name(getabiindex(gp.sp)), "sp") == 0);
    assert(strcmp(get_abi_name(getabiindex(pstate)), "pstate") == 0);
  #if defined(FLOATS) || defined(VECTOR)
    assert(strcmp(get_abi_name(getabiindex(fpsr)), "fpsr") == 0);
    assert(strcmp(get_abi_name_float(getabiindex_float(d0)), "d0") == 0);
  #endif
#endif
  #ifdef VECTOR
    assert(strcmp(get_abi_name(getabiindex_vec(v0)), "v0") == 0);
  #endif

    for (unsigned with_exception=0; with_exception < 2; with_exception++) {
        struct result r;

        #if MAX_SEQ_LEN < 2
        // We can't test exception with only 1 instruction since we use
        // an illegal instruction after the valid one to do that
        if (with_exception) {
            continue;
        }
        #endif

        // Test simple addition
        uint32_t instr;
        #if defined(__riscv)
        // addi t0, t0, 1
        instr = 0x00128293;
        #elif defined(__aarch64__)
        // add x0, x1, 1
        instr = 0x91000420;
        #endif

        #ifdef VERBOSE
        printf("Running simple addition test case. With exception: %d\n", with_exception);
        #endif
        if (!with_exception) {
            r = run_with_instr(instr);
            assert(r.signum == 0);
        } else {
            uint32_t seq[2] = {instr, 0};
            r = run_with_instr_seq((uint32_t*)&seq, 2, 0, 0);
            assert(r.signum == SIGILL);
        }

        #if defined(__riscv)
        assert(regs.gp.t0+1 == r.regs_result.gp.t0);
        assert(regs.gp.sp   == r.regs_result.gp.sp);
        assert(regs.gp.tp   == r.regs_result.gp.tp);
        assert(regs.gp.ra   == r.regs_result.gp.ra);
        #else
        assert(regs.gp.x1+1 == r.regs_result.gp.x0);
        assert(regs.gp.sp   == r.regs_result.gp.sp);
        assert(regs.gp.x30  == r.regs_result.gp.x30);
        #endif

        free_result(&r);

#ifdef VECTOR
        #ifdef VERBOSE
        printf("Running simple vector load test case. With exception: %d\n", with_exception);
        #endif

        // Test simple vector load
        vv v0;
        ASSIGN_16(v0, 0x0000000080800000, 0x00000000000000ff);
    #if defined(__riscv)
        regs.gp.a5 = (uint64_t)&v0;
        // vle v0, 0(a5)
        instr = 0x2078007;
    #elif defined(__aarch64__)
        regs.gp.x1 = (uint64_t)&v0;
        // ld1 { v0.16b }, [x1]
        instr = 0x4c407020;
    #endif

        if (!with_exception) {
            r = run_with_instr(instr);
            assert(r.signum == 0);
        } else {
            uint32_t seq[2] = {instr, 0};
            r = run_with_instr_seq((uint32_t*)&seq, 2, 0, 0);
            assert(r.signum == SIGILL);
        }

        assert(memcmp(&v0, &r.regs_result.vec.v0, sizeof(v0)) == 0);

        free_result(&r);
#endif /* VECTOR */
    }

#ifdef AUTO_MAP_MEM
    #ifdef VERBOSE
    printf("Running check mem test case 1.\n");
    #endif

    // Test page-boundary store
                      // NOTE: randomly picked so that the hashing function
                      // gives two writable mappings
    uint64_t base = 0x848ee000;
    uint64_t target = base + 0xffe;
    uint64_t val = 0x81221483d22ef611;
    uint32_t instr;
    #if defined(__riscv)
    // sd x1,   1(x2)
    instr = 0x1130a3;
    #elif defined(__aarch64__)
    // str x1,  [x2, #1]
    instr = 0xf8001041;
    #endif
    regs.gp.x1 = val;
    regs.gp.x2 = target;
    struct result r = run_with_instr(instr);
    assert(r.signum == 0);
    assert(r.n_mem_changes == 1);
    assert(r.mem_changes[0].start == target + 1);
    assert(r.mem_changes[0].n == 8);
    assert(*(uint64_t*)r.mem_changes[0].val == val);

    static_assert(CHECK_MEM_MAX_NUMBER_MEM_CHANGES < 1<<(8*sizeof(r.n_mem_changes)), "check mem counter should not overflow 1 byte");
    free_result(&r);

    #ifdef VERBOSE
    printf("Running check mem test case 2.\n");
    #endif

    // Test page-end store
    #if defined(__riscv)
    // sd x1,   0(x2)
    instr = 0x113023;
    #elif defined(__aarch64__)
    // str x1,  [x2, #0]
    instr = 0xf9000041;
    #endif
    target = base + 0xff8;
    regs.gp.x1 = val;
    regs.gp.x2 = target;
    r = run_with_instr(instr);
    assert(r.signum == 0);
    assert(r.n_mem_changes == 1);
    assert(r.mem_changes[0].start == target);
    assert(r.mem_changes[0].n == 8);
    assert(*(uint64_t*)r.mem_changes[0].val == val);

    free_result(&r);
#endif /* CHECK_MEM */

    #if defined(__riscv) && defined(VECTOR)
    // TODO: refactor for riscv and remove this here?
    // Read out maximum physical vector size from the hardware
    uint64_t max_vec_size;
    asm volatile (
        "vsetvli %0, x0, e8, m1"
        : "=r"(max_vec_size) ::
    );
    // We check this because this introduces many differences with indexed loads, even when the vector
    // reg size is set in the runner. Normal vector instructions are fine.
    // See: https://old.reddit.com/r/RISCV/comments/1fmn0o1/vector_indexed_loads_with_varying_vlen/
    // Uncomment the check if you still want to fuzz clients of varying vector reg size.
    if (max_vec_size != VEC_REG_SIZE) {
        printf("The vector size mismatches the one of the fuzzer:\nHardware: %ld (%ldB) Fuzzer %d (%dB)\nYou can ignore this warning by commenting out the check but read the comment.\n", max_vec_size*8, max_vec_size, VEC_REG_SIZE*8, VEC_REG_SIZE);
        exit(EXIT_FAILURE);
    }
    #endif

    runner_tests_running = 0;

#ifdef VERBOSE
    printf("Finished runner_init\n\n\n");
#endif
}

void print_diff(struct regs* regs_before, struct result* r) {
    print_reg_diff(regs_before, &r->regs_result);

#ifdef CHECK_MEM
    if (r->n_mem_changes == 0) {
        printf("no mem changes recorded\n");
    } else {
        printf("mem changes (%d):\n", r->n_mem_changes);
        printf("base               n    val\n");
        for (int i = 0; i < r->n_mem_changes; i++) {
            printf("0x%016lx %4d ", r->mem_changes[i].start, r->mem_changes[i].n);
            print_hex(r->mem_changes[i].val, r->mem_changes[i].n);
            printf("\n");
        }
    }
#endif
}

void log_input(FILE* file, uint32_t* instr_seq, unsigned n, const struct regs *regs_before, struct mapping* mappings, unsigned mappings_n) {
    fprintf(file, "input:\n");
    fprintf(file, "  instr_seq:\n");
    for (unsigned i = 0; i < n; i++) {
        fprintf(file, "  - 0x%08x\n", instr_seq[i]);
    }
    fprintf(file, "  regs:\n");
    fprintf(file, "    gp:\n");
    LOOP_OVER_GP(regs_before,
        fprintf(file, "      %s: 0x%lx\n", get_abi_name(abi_i), *val);
    )
#if defined(FLOATS) && !defined(VECTOR)
    fprintf(file, "    fp:\n");
    LOOP_OVER_FP(regs_before,
        fprintf(file, "      %s: 0x%lx\n", get_abi_name_float(abi_i), val->u);
    )
#endif
#ifdef VECTOR
    fprintf(file, "    vec:\n");
    LOOP_OVER_VECTOR_REGS(regs_before,
        fprintf(file, "      %s: ", get_abi_name(abi_i));
        fprint_vec(file, (uint8_t*)val, sizeof(*val));
        fprintf(file, "\n");
    )
#endif

    if (mappings != 0 && mappings_n != 0) {
        fprintf(file, "mappings:\n");
        for (unsigned i = 0; i < mappings_n; i++) {
            struct mapping* mapping = &mappings[i];
            fprintf(file, "- start: 0x%lx\n", mapping->start);
            fprintf(file, "  n: 0x%lx\n", mapping->n);
            fprintf(file, "  prot: 0x%x\n", mapping->prot);
            fprintf(file, "  val: \"");
            for (unsigned j = 0; j < mapping->n/sizeof(uint64_t); j++) {
                fprintf(file, "%016lx", ((uint64_t*)mapping->val)[j]);
            }
            fprintf(file, "\"\n");
        }
    }
}

void log_result(FILE *file, struct result* result, const struct regs *regs_before) {
    struct regs* regs_after = &result->regs_result;

    fprintf(file, "- result:\n");
    fprintf(file, "    signum: 0x%x\n", result->signum);
    if (result->signum != 0) {
        fprintf(file, "    si_addr: 0x%lx\n", result->si_addrr);
        fprintf(file, "    si_pc: 0x%lx\n", result->si_pc);
        fprintf(file, "    si_code: 0x%x\n", result->si_code);
    }

    fprintf(file, "    regs_after:");
    int no_diff = 1;
    LOOP_OVER_GP_DIFF(regs_before, regs_after,
        if (no_diff) {
            fprintf(file, "\n");
            no_diff = 0;
        }
        fprintf(file, "      %s: 0x%lx\n", get_abi_name(abi_i), *after);
    )
#if defined(__aarch64__)
    if (regs_before->pstate != regs_after->pstate) {
        if (no_diff) {
            fprintf(file, "\n");
            no_diff = 0;
        }
        fprintf(file, "      pstate: 0x%lx\n", regs_after->pstate);
    }
    #if defined(FLOATS) || defined(VECTOR)
    if (regs_before->fpsr != regs_after->fpsr) {
        if (no_diff) {
            fprintf(file, "\n");
            no_diff = 0;
        }
        fprintf(file, "      %s: 0x%lx\n", get_abi_name(getregindex(fpsr)), regs_after->fpsr);
    }
    #endif
#elif defined(__riscv)
    #if defined(FLOATS)
    if (regs_before->fcsr != regs_after->fcsr) {
        if (no_diff) {
            fprintf(file, "\n");
            no_diff = 0;
        }
        fprintf(file, "      %s: 0x%lx\n", get_abi_name(getregindex(fcsr)), regs_after->fcsr);
    }
    #endif
#endif
#if defined(FLOATS) && !defined(VECTOR)
    LOOP_OVER_FP_DIFF(regs_before, regs_after,
        if (no_diff) {
            fprintf(file, "\n");
            no_diff = 0;
        }
        fprintf(file, "      %s: 0x%lx\n", get_abi_name_float(abi_i), after->u);
    )
#endif
#ifdef VECTOR
    LOOP_OVER_VECTOR_REGS_DIFF(regs_before, regs_after,
        if (no_diff) {
            fprintf(file, "\n");
            no_diff = 0;
        }
        fprintf(file, "      %s: ", get_abi_name(abi_i));
        fprint_vec(file, (uint8_t*)after, sizeof(*after));
        fprintf(file, "\n");
    )
#endif
    if (no_diff) {
        fprintf(file, " []\n");
        no_diff = 0;
    }

#ifdef CHECK_MEM
    if (result->n_mem_changes == 0) {
        fprintf(file, "    mem_diffs: []\n");
    } else {
        fprintf(file, "    mem_diffs:\n");
        for (int i = 0; i < result->n_mem_changes; i++) {
            fprintf(file, "    - start: 0x%016lx\n", result->mem_changes[i].start);
            fprintf(file, "      n: 0x%x\n", result->mem_changes[i].n);
            fprintf(file, "      val: ");
            fprint_hex(file, result->mem_changes[i].val, result->mem_changes[i].n);
            fprintf(file, "\n");
        }
    }
#endif
}

void log_repro(FILE *file, struct result** results, unsigned n_results, uint32_t* instr_seq, unsigned n, const struct regs *regs_before, struct mapping* mappings, unsigned mappings_n, cpu_info* cpu) {
    /* FILE *file = fopen(filename, "w"); */
    /* assert(file); */

    log_input(file, instr_seq, n, regs_before, mappings, mappings_n);

    fprintf(file, "results:\n");
    for (unsigned i = 0; i < n_results; i++) {
        log_result(file, results[i], regs_before);
    }

/* #ifdef META */
/*     printf("%7s\t%016lx -> %016lx\t%lu\n", "cycle", meta_pre.cycle, meta_post.cycle, meta_post.cycle-meta_pre.cycle); */
/* #endif */

    fprintf(file, "core: %d\n", cpu->processor);
    fprintf(file, "midr: 0x%08x\n", cpu->midr);

#if !defined(VECTOR) && !defined(FLOATS) && !defined(CHECK_MEM) && !defined(VERBOSE)
    fprintf(file, "flags: []\n");
#else
    fprintf(file, "flags:\n");
    #ifdef VECTOR
    fprintf(file, "- -DVECTOR\n");
    #endif
    #ifdef FLOATS
    fprintf(file, "- -DFLOATS\n");
    #endif
    #ifdef CHECK_MEM
    fprintf(file, "- -DCHECK_MEM\n");
    #endif
    #ifdef AUTO_MAP_MEM
    fprintf(file, "- -DAUTO_MAP_MEM\n");
    #endif
    #ifdef VERBOSE
    fprintf(file, "- -DVERBOSE\n");
    #endif
#endif

    fprintf(file, "arch: aarch64\n");

    fclose(file);
}

#ifdef CHECK_MEM
int mem_change_equal(const struct mem_change* m1, const struct mem_change* m2) {
    if (m1->start != m2->start) {
        return 0;
    } else if (m1->n != m2->n) {
        return 0;
    } else {
        return memcmp(m1->val, m2->val, m1->n) == 0;
    }
}
#endif

int result_equal(const struct result* r1, const struct result* r2) {
    if (r1->signum != r2->signum) {
        return 0;
    } else if (r1->si_addrr != r2->si_addrr) {
        return 0;
    } else if (r1->si_pc != r2->si_pc) {
        return 0;
    } else if (r1->si_code != r2->si_code) {
        return 0;
    } else if (memcmp(&r1->regs_result, &r2->regs_result, sizeof(r1->regs_result)) != 0) {
        return 0;
    }

#ifdef CHECK_MEM
    if (r1->n_mem_changes != r2->n_mem_changes) {
        return 0;
    }

    for (unsigned i = 0; i < r1->n_mem_changes; i++) {
        if (!mem_change_equal(&r1->mem_changes[i], &r2->mem_changes[i])) {
            return 0;
        }
    }
#endif
    return 1;
}

void setup_memory_mapping(struct mapping* mapping) {
    mapping->fd = portable_shmem_create("memory_mapping", mapping->n);
    check_and_map_shmem_fixed((void*)mapping->start, mapping->n, mapping->prot, mapping->fd);
    mapping->rw_mapping = (uint8_t*)check_and_map_shmem(0, mapping->n, PROT_READ|PROT_WRITE, mapping->fd, 0);
    if (!mapping->val) {
        mapping->val = malloc(mapping->n);
    }
}

void setup_memory_mappings(struct mapping* mappings, unsigned n) {
    for (unsigned i = 0; i < n; i++) {
        struct mapping* mapping = &mappings[i];
        setup_memory_mapping(mapping);
    }
}

void free_memory_mapping(struct mapping* mapping) {
    int res = munmap(mapping->rw_mapping, mapping->n);
    assert(res == 0);
    mapping->rw_mapping = NULL;
    res = munmap((void*)mapping->start, mapping->n);
    assert(res == 0);
    free(mapping->val);
    mapping->val = NULL;
    close(mapping->fd);
    mapping->fd = 0;
}

void free_memory_mappings(struct mapping* mappings, unsigned n) {
    for (unsigned i = 0; i < n; i++) {
        struct mapping* mapping = &mappings[i];
        free_memory_mapping(mapping);
    }
}

void load_memory_mapping(struct mapping* mapping) {
    assert(mapping->rw_mapping && mapping->val);
    memcpy((void*)mapping->rw_mapping, mapping->val, mapping->n);
}

void load_memory_mappings(struct mapping* mappings, unsigned n) {
    for (unsigned i = 0; i < n; i++) {
        struct mapping* mapping = &mappings[i];
        load_memory_mapping(mapping);
    }
}
