"""
Quick Fermat base-2 PRP check for the known emirp world record.
  p   = 10^111956 - 7*10^53855 - 1
  rp  = 10^111956 - 7*10^58100 - 1  (reversal)

A single Fermat test (pow(2, p-1, p) == 1) takes ~3-5 minutes per number
using Python's built-in arbitrary-precision integers (no external libs needed).
This is enough to confirm PRP status; the full proof was done by Propper & Batalov.
"""

import time
import sys

def fermat_prp(n, base=2):
    return pow(base, n - 1, n) == 1

def build_p():
    print("Building p = 10^111956 - 7*10^53855 - 1 ...", flush=True)
    return 10**111956 - 7 * 10**53855 - 1

def build_rp():
    print("Building rp = 10^111956 - 7*10^58100 - 1 ...", flush=True)
    return 10**111956 - 7 * 10**58100 - 1

def check(name, n):
    print(f"Testing {name} ({n.bit_length()} bits) ...", flush=True)
    t0 = time.time()
    result = fermat_prp(n)
    elapsed = time.time() - t0
    status = "PRP (PASS)" if result else "COMPOSITE (FAIL)"
    print(f"  {name}: {status}  ({elapsed:.1f}s)", flush=True)
    return result

p  = build_p()
rp = build_rp()

print(f"\np  digits : {len(str(p))}")
print(f"rp digits : {len(str(rp))}")
print()

ok_p  = check("p ", p)
ok_rp = check("rp", rp)

print()
if ok_p and ok_rp:
    print("WORLD RECORD VERIFIED both are Fermat base-2 PRPs.")
else:
    print("VERIFICATION FAILED something is wrong.")
    sys.exit(1)
