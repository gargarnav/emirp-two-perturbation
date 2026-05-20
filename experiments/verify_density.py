import sympy
import sys

def main():
    n_values = [50, 75, 100]

    print("n    | single candidates | single hits | single rate | double candidates | double hits | double rate | ratio")
    print("-----|-------------------|-------------|-------------|-------------------|-------------|-------------|------")
    sys.stdout.flush()

    for n in n_values:

        single_candidates = 0
        single_hits = 0

        for k in range(1, 1000):
            print(f"Progress: n={n} single-perturbation k={k}/999", file=sys.stderr, end="\r")
            str_k_len = len(str(k))
            for m in range(n // 4, 3 * n // 4):
                if m == n - m - str_k_len:
                    continue

                p = 10**n - k * 10**m - 1
                rev_m = n - m - str_k_len
                rev_p = 10**n - k * 10**rev_m - 1

                single_candidates += 1
                if sympy.isprime(p) and sympy.isprime(rev_p):
                    single_hits += 1
                    print(f"HIT [single] n={n} p=10^{n}-{k}*10^{m}-1 digits={n}")
                    sys.stdout.flush()

        single_rate = single_hits / single_candidates if single_candidates > 0 else 0.0

        double_candidates = 0
        double_hits = 0

        print(" " * 60, file=sys.stderr, end="\r")
        m1_step = 1
        for a in range(1, 10):
            for b in range(1, 10):
                print(f"Progress: n={n} double-perturbation a={a}/9 b={b}/9", file=sys.stderr, end="\r")
                for m1 in range(n // 4, 3 * n // 4, m1_step):
                    for m2 in range(m1 + 1, 3 * n // 4):

                        rev_m1 = n - m1 - 1
                        rev_m2 = n - m2 - 1
                        if m1 == rev_m1 or m1 == rev_m2 or m2 == rev_m1 or m2 == rev_m2:
                            continue

                        p = 10**n - a * 10**m1 - b * 10**m2 - 1
                        rev_p = 10**n - a * 10**rev_m1 - b * 10**rev_m2 - 1

                        if p <= 0 or rev_p <= 0:
                            continue

                        double_candidates += 1
                        if sympy.isprime(p) and sympy.isprime(rev_p):
                            double_hits += 1
                            print(f"HIT [double] n={n} p=10^{n}-{a}*10^{m1}-{b}*10^{m2}-1 digits={n}")
                            sys.stdout.flush()

        double_rate = double_hits / double_candidates if double_candidates > 0 else 0.0
        ratio = double_rate / single_rate if single_rate > 0 else 0.0

        print(" " * 60, file=sys.stderr, end="\r")
        print(f"{n:<4} | {single_candidates:<17} | {single_hits:<11} | {single_rate:<11.4e} | {double_candidates:<17} | {double_hits:<11} | {double_rate:<11.4e} | {ratio:.2f}")
        sys.stdout.flush()

if __name__ == "__main__":
    main()
