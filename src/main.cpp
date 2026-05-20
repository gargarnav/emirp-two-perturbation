#include <iostream>
#include <string>
#include <thread>
#include <vector>
#include <mutex>
#include <atomic>
#include <sstream>
#include <stdexcept>
#include <cstring>
#include <cassert>
#include <algorithm>
#include <unordered_set>

#include "pari_wrapper.h"
#include "sieve.h"
#include "candidate_gen.h"
#include "logger.h"
#include "pfgw.h"
#include "progress.h"

enum class RunMode { SIEVE, PROVE };

struct Config {
    RunMode   run_mode  = RunMode::SIEVE;
    SearchMode search_mode = SearchMode::SINGLE;
    int  n_min    = 111957;
    int  n_max    = 200000;
    int  threads  = (int)std::thread::hardware_concurrency();
    std::string out_base  = "emirp_candidates";  
    std::string p_prp     = "";   
    std::string rev_prp   = "";   
    std::string meta_file = "";   
    std::string logfile   = "emirp_results.log";
};

static void print_usage(const char* prog) {
    std::cerr
        << "Usage:\n"
        << "  " << prog << " --mode sieve  [options]   # generate PFGW input files\n"
        << "  " << prog << " --mode prove  --p-prp <file> --rev-prp <file> --meta <file>\n"
        << "\nSieve options:\n"
        << "  --search single|double|asym  (default: single)\n"
        << "  --n-min N    (default: 111957)\n"
        << "  --n-max N    (default: 200000)\n"
        << "  --threads T  (default: hardware_concurrency)\n"
        << "  --out BASE   (default: emirp_candidates)\n"
        << "\nAfter sieve, run PFGW:\n"
        << "  pfgw64 -f emirp_candidates_p.txt   -o emirp_candidates_p_prp.txt\n"
        << "  pfgw64 -f emirp_candidates_rev.txt -o emirp_candidates_rev_prp.txt\n"
        << "\nThen prove:\n"
        << "  " << prog << " --mode prove "
        << "--p-prp emirp_candidates_p_prp.txt "
        << "--rev-prp emirp_candidates_rev_prp.txt "
        << "--meta emirp_candidates_meta.txt\n";
}

static Config parse_args(int argc, char** argv) {
    Config cfg;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--help" || a == "-h") { print_usage(argv[0]); exit(0); }
        else if (a == "--mode" && i+1 < argc) {
            std::string m = argv[++i];
            if      (m == "sieve")  cfg.run_mode = RunMode::SIEVE;
            else if (m == "prove")  cfg.run_mode = RunMode::PROVE;
            else throw std::invalid_argument("Unknown --mode: " + m);
        }
        else if (a == "--search" && i+1 < argc) {
            std::string m = argv[++i];
            if      (m == "single") cfg.search_mode = SearchMode::SINGLE;
            else if (m == "double") cfg.search_mode = SearchMode::DOUBLE;
            else if (m == "asym")   cfg.search_mode = SearchMode::ASYM;
            else throw std::invalid_argument("Unknown --search: " + m);
        }
        else if (a == "--n-min"    && i+1 < argc) cfg.n_min    = std::stoi(argv[++i]);
        else if (a == "--n-max"    && i+1 < argc) cfg.n_max    = std::stoi(argv[++i]);
        else if (a == "--threads"  && i+1 < argc) cfg.threads  = std::stoi(argv[++i]);
        else if (a == "--out"      && i+1 < argc) cfg.out_base = argv[++i];
        else if (a == "--p-prp"    && i+1 < argc) cfg.p_prp    = argv[++i];
        else if (a == "--rev-prp"  && i+1 < argc) cfg.rev_prp  = argv[++i];
        else if (a == "--meta"     && i+1 < argc) cfg.meta_file = argv[++i];
        else if (a == "--logfile"  && i+1 < argc) cfg.logfile  = argv[++i];
    }
    return cfg;
}

#ifndef NDEBUG
static constexpr int CHECK_INTERVAL = 1000;
static constexpr int CHECK_PRIMES   = 16;

static void verify_rolling(
    const Sieve& sv,
    const std::vector<uint64_t>& pow10m,   int m,
    const std::vector<uint64_t>& pow10rev1, int rev_m1,
    const std::vector<uint64_t>& pow10rev2, int rev_m2)
{
    auto ref = small_primes();
    int limit = std::min(CHECK_PRIMES, (int)ref.size());
    for (int qi = 0; qi < limit; ++qi) {
        uint64_t q = ref[qi];
        assert(pow10m[qi] == powmod(10, (uint64_t)m, q) &&
               "Rolling pow10m drifted step_forward bug");
        if (rev_m1 >= 0 && rev_m1 < sv.n())
            assert(pow10rev1[qi] == powmod(10, (uint64_t)rev_m1, q) &&
                   "Rolling pow10rev1 drifted step_backward bug (lk=1)");
        if (rev_m2 >= 0 && rev_m2 < sv.n())
            assert(pow10rev2[qi] == powmod(10, (uint64_t)rev_m2, q) &&
                   "Rolling pow10rev2 drifted step_backward bug (lk=2)");
    }
}
#endif

static std::string pfgw_expr_single(int n, long k, int m) {
    std::ostringstream s;
    s << "10^" << n << "-" << k << "*10^" << m << "-1";
    return s.str();
}

static std::string pfgw_expr_rev_single(int n, long k, int m) {
    int rev_m = n - m - digit_count(k);
    std::ostringstream s;
    s << "10^" << n << "-" << k << "*10^" << rev_m << "-1";
    return s.str();
}

static void sieve_single_n(
    int n, int t_id, int n_threads,
    PfgwWriter& writer,
    ProgressBar& bar,
    std::atomic<long long>& survivors)
{
    Sieve sv(n);
    int m_lo = n / 4;
    int m_hi = 3 * n / 4;
    int span = m_hi - m_lo + 1;

    int slice = (span + n_threads - 1) / n_threads;
    int my_lo = m_lo + t_id * slice;
    int my_hi = std::min(m_lo + (t_id + 1) * slice - 1, m_hi);
    if (my_lo > my_hi) return;

    std::vector<uint64_t> pow10m, pow10rev1, pow10rev2;
    sv.init_rolling(my_lo, pow10m);

    int rev1_start = n - my_lo - 1;
    int rev2_start = n - my_lo - 2;
    if (rev1_start >= 0 && rev1_start < n) sv.init_rolling(rev1_start, pow10rev1);
    else pow10rev1.assign(sv.num_primes(), 0);
    if (rev2_start >= 0 && rev2_start < n) sv.init_rolling(rev2_start, pow10rev2);
    else pow10rev2.assign(sv.num_primes(), 0);

    for (int m = my_lo; m <= my_hi; ++m) {
        int rev_m1 = n - m - 1;
        int rev_m2 = n - m - 2;

#ifndef NDEBUG
        if ((m - my_lo) % CHECK_INTERVAL == 0)
            verify_rolling(sv, pow10m, m, pow10rev1, rev_m1, pow10rev2, rev_m2);
#endif

        if (rev_m1 >= 0 && rev_m1 < n) {
            for (int k = 1; k <= 9; ++k) {
                if (rev_m1 == m) continue;
                if (!sv.passes_fast(k, pow10m))        continue;
                if (!sv.passes_rev_fast(k, pow10rev1)) continue;

                std::ostringstream lbl;
                lbl << "10^" << n << " - " << k << "*10^" << m << " - 1";
                writer.write(n, k, m,
                    pfgw_expr_single(n, k, m),
                    pfgw_expr_rev_single(n, k, m),
                    lbl.str());
                survivors.fetch_add(1, std::memory_order_relaxed);
            }
        }

        if (rev_m2 >= 0 && rev_m2 < n) {
            for (int k = 10; k <= 99; ++k) {
                if (rev_m2 == m) continue;
                if (!sv.passes_fast(k, pow10m))        continue;
                if (!sv.passes_rev_fast(k, pow10rev2)) continue;

                std::ostringstream lbl;
                lbl << "10^" << n << " - " << k << "*10^" << m << " - 1";
                writer.write(n, k, m,
                    pfgw_expr_single(n, k, m),
                    pfgw_expr_rev_single(n, k, m),
                    lbl.str());
                survivors.fetch_add(1, std::memory_order_relaxed);
            }
        }

        sv.step_forward(pow10m);
        sv.step_backward(pow10rev1);
        sv.step_backward(pow10rev2);
        bar.advance(1);
    }
}

static void sieve_double_n(
    int n, int t_id, int n_threads,
    PfgwWriter& writer,
    ProgressBar& bar,
    std::atomic<long long>& survivors)
{
    Sieve sv(n);
    int m_lo = n / 4;
    int m_hi = 3 * n / 4;
    int m1_span = m_hi - m_lo + 1;
    int slice = (m1_span + n_threads - 1) / n_threads;
    int m1_lo = m_lo + t_id * slice;
    int m1_hi = std::min(m_lo + (t_id + 1) * slice - 1, m_hi);

    for (int a = 1; a <= 9; ++a) {
        for (int b = 1; b <= 9; ++b) {
            for (int m1 = m1_lo; m1 <= m1_hi; ++m1) {
                for (int m2 = m_lo; m2 < m1; ++m2) {
                    int rm1 = n - m1 - 1, rm2 = n - m2 - 1;
                    if ((rm1 == m1 && rm2 == m2) || (rm1 == m2 && rm2 == m1)) continue;
                    if (!sv.passes_double(a, m1, b, m2))     continue;
                    if (!sv.passes_rev_double(a, m1, b, m2)) continue;

                    std::ostringstream p_expr, rev_expr, lbl;
                    p_expr   << "10^" << n << "-" << a << "*10^" << m1 << "-" << b << "*10^" << m2 << "-1";
                    rev_expr << "10^" << n << "-" << a << "*10^" << rm1 << "-" << b << "*10^" << rm2 << "-1";
                    lbl << "10^" << n << " - " << a << "*10^" << m1
                        << " - " << b << "*10^" << m2 << " - 1";
                    writer.write(n, a * 100 + b, m1 * 1000000 + m2,
                                 p_expr.str(), rev_expr.str(), lbl.str());
                    survivors.fetch_add(1, std::memory_order_relaxed);
                }
                bar.advance(1);
            }
        }
    }
}

static void sieve_asym_n(
    int n, int t_id, int n_threads,
    PfgwWriter& writer,
    ProgressBar& bar,
    std::atomic<long long>& survivors)
{
    Sieve sv(n);
    int m_lo = n / 4;
    int m_hi = 3 * n / 4;
    int span = m_hi - m_lo + 1;
    int slice = (span + n_threads - 1) / n_threads;
    int my_lo = m_lo + t_id * slice;
    int my_hi = std::min(m_lo + (t_id + 1) * slice - 1, m_hi);

    for (int A : {2, 4, 8}) {
        for (int k = 1; k <= 99; ++k) {
            for (int m = my_lo; m <= my_hi; ++m) {
                if (!sv.passes_asym(A, k, m)) continue;
                std::string p_expr   = build_asym(A, n, k, m);
                std::string rev_expr = build_rev_asym(A, n, k, m);
                std::ostringstream lbl;
                lbl << A << "*10^" << n << " - " << k << "*10^" << m << " - 1";
                writer.write(n, k, m, p_expr, rev_expr, lbl.str());
                survivors.fetch_add(1, std::memory_order_relaxed);
            }
        }
    }
    bar.advance(my_hi - my_lo + 1);
}

struct WorkItem { int n; };

static void sieve_worker(
    const Config& cfg,
    std::vector<WorkItem>& work,
    std::atomic<int>& work_idx,
    int t_id,
    PfgwWriter& writer,
    ProgressBar& bar,
    std::atomic<long long>& survivors)
{
    while (true) {
        int idx = work_idx.fetch_add(1);
        if (idx >= (int)work.size()) break;
        int n = work[idx].n;

        if (t_id == 0) {
            bar.set_status("n=" + std::to_string(n)
                           + " found=" + std::to_string(survivors.load()));
        }

        switch (cfg.search_mode) {
            case SearchMode::SINGLE:
                sieve_single_n(n, t_id, cfg.threads, writer, bar, survivors);
                break;
            case SearchMode::DOUBLE:
                sieve_double_n(n, t_id, cfg.threads, writer, bar, survivors);
                break;
            case SearchMode::ASYM:
                sieve_asym_n(n, t_id, cfg.threads, writer, bar, survivors);
                break;
        }
    }
}

static long long total_m_steps(const Config& cfg) {
    long long total = 0;
    for (int n = cfg.n_min; n <= cfg.n_max; ++n) {

        long long m_span = (3 * n / 4) - (n / 4) + 1;

        total += m_span;  
    }
    return total;
}

static void run_prove(const Config& cfg, Logger& log) {
    if (cfg.p_prp.empty() || cfg.rev_prp.empty() || cfg.meta_file.empty()) {
        std::cerr << "Prove mode requires --p-prp, --rev-prp, and --meta.\n";
        return;
    }

    log.info("Parsing PFGW PRP outputs...");
    auto p_prps   = parse_pfgw_prp(cfg.p_prp);
    auto rev_prps = parse_pfgw_prp(cfg.rev_prp);

    std::unordered_set<std::string> p_set(p_prps.begin(), p_prps.end());
    std::unordered_set<std::string> rev_set(rev_prps.begin(), rev_prps.end());

    log.info("p PRPs: "   + std::to_string(p_set.size()));
    log.info("rev PRPs: " + std::to_string(rev_set.size()));

    std::ifstream meta(cfg.meta_file);
    if (!meta.is_open()) {
        std::cerr << "Cannot open meta file: " << cfg.meta_file << "\n";
        return;
    }

    pari_global_init();
    std::mutex proof_mutex;

    std::string line;
    int pair_prp = 0, pair_proven = 0;

    while (std::getline(meta, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream iss(line);
        long long idx; int n; long k; int m; std::string label;
        if (!(iss >> idx >> n >> k >> m)) continue;
        std::getline(iss, label);

        std::string p_expr   = pfgw_expr_single(n, k, m);
        std::string rev_expr = pfgw_expr_rev_single(n, k, m);

        if (p_set.count(p_expr) && rev_set.count(rev_expr)) {
            ++pair_prp;
            log.log("PRP_PAIR n=" + std::to_string(n)
                    + " template=\"" + label + "\""
                    + " digits=" + std::to_string(n));

            log.info("Running isprime on p...");
            auto rp = proven_prime(build_single(n, k, m), proof_mutex);

            log.info("Running isprime on rev(p)...");
            auto rr = proven_prime(build_rev_single(n, k, m), proof_mutex);

            if (rp == PrimalityResult::PRIME && rr == PrimalityResult::PRIME) {
                ++pair_proven;
                log.log("PRIME_PAIR n=" + std::to_string(n)
                        + " template=\"" + label + "\" PROVEN");
            } else {
                log.log("PRP_UNPROVEN n=" + std::to_string(n)
                        + " template=\"" + label + "\""
                        + " (isprime inconclusive escalate to PRIMO)");
            }
        }
    }

    log.info("Done. PRP pairs found: " + std::to_string(pair_prp)
             + "  Proven: " + std::to_string(pair_proven));
}

int main(int argc, char** argv) {
    Config cfg;
    try { cfg = parse_args(argc, argv); }
    catch (const std::exception& e) {
        std::cerr << "Argument error: " << e.what() << "\n";
        print_usage(argv[0]);
        return 1;
    }

    Logger log(cfg.logfile);

    if (cfg.run_mode == RunMode::PROVE) {
        run_prove(cfg, log);
        return 0;
    }

    std::string mode_str = (cfg.search_mode == SearchMode::SINGLE ? "single" :
                            cfg.search_mode == SearchMode::DOUBLE ? "double" : "asym");
    log.info("Sieve mode: search=" + mode_str
             + " n=[" + std::to_string(cfg.n_min) + "," + std::to_string(cfg.n_max) + "]"
             + " threads=" + std::to_string(cfg.threads));
    log.info("Output base: " + cfg.out_base);
    log.info("After sieve, run:");
    log.info("  pfgw64 -f " + cfg.out_base + "_p.txt   -o " + cfg.out_base + "_p_prp.txt");
    log.info("  pfgw64 -f " + cfg.out_base + "_rev.txt -o " + cfg.out_base + "_rev_prp.txt");

    PfgwWriter writer(cfg.out_base);

    long long total_steps = total_m_steps(cfg);
    ProgressBar bar(total_steps);
    std::atomic<long long> survivors{0};

    std::vector<WorkItem> work;
    for (int n = cfg.n_min; n <= cfg.n_max; ++n) work.push_back({n});
    std::atomic<int> work_idx{0};

    std::vector<std::thread> threads;
    threads.reserve(cfg.threads);
    for (int t = 0; t < cfg.threads; ++t) {
        threads.emplace_back(sieve_worker,
            std::cref(cfg), std::ref(work), std::ref(work_idx), t,
            std::ref(writer), std::ref(bar), std::ref(survivors));
    }
    for (auto& th : threads) th.join();

    bar.set_status("n=" + std::to_string(cfg.n_max)
                   + " found=" + std::to_string(survivors.load()));
    bar.finish();

    log.info("Sieve complete. Candidates written: " + std::to_string(writer.count()));
    log.info("  " + cfg.out_base + "_p.txt");
    log.info("  " + cfg.out_base + "_rev.txt");
    log.info("  " + cfg.out_base + "_meta.txt");

    return 0;
}
