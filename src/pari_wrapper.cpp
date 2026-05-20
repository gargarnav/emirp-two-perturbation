#include "pari_wrapper.h"
#include <pari/pari.h>
#include <stdexcept>
#include <mutex>

static thread_local pari_thread tl_pari_thread;

void pari_global_init() {
    pari_init(1000000000UL, 2);  
}

void pari_thread_start() {

    pari_thread_alloc(&tl_pari_thread, 128UL * 1024 * 1024, nullptr);
}

void pari_thread_stop() {
    pari_thread_free(&tl_pari_thread);
}

static GEN gen_from_str(const std::string& s) {
    return gp_read_str(s.c_str());
}

PrimalityResult fermat_prp(const std::string& num_str) {
    pari_sp av = avma;
    GEN n = gen_from_str(num_str);

    GEN exp = subis(n, 1);
    GEN res = Fp_pow(gen_2, exp, n);
    bool is_prp = equalii(res, gen_1);
    avma = av;
    return is_prp ? PrimalityResult::PRP : PrimalityResult::COMPOSITE;
}

PrimalityResult miller_rabin(const std::string& num_str, int rounds) {
    pari_sp av = avma;
    GEN x = gen_from_str(num_str);
    long r = millerrabin(x, rounds);
    avma = av;
    return (r == 1) ? PrimalityResult::PRP : PrimalityResult::COMPOSITE;
}

PrimalityResult proven_prime(const std::string& num_str, std::mutex& proof_mutex) {

    std::lock_guard<std::mutex> lock(proof_mutex);
    pari_sp av = avma;
    GEN x = gen_from_str(num_str);
    long r = isprime(x);
    avma = av;
    if (r == 1) return PrimalityResult::PRIME;

    return PrimalityResult::PRP;
}
