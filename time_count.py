import argparse
import csv
import math
import subprocess
import sys
from pathlib import Path

import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parents[0]
BUILD_DIR = ROOT / "build"
EXE = BUILD_DIR / ("sort_demo.exe" if sys.platform == "win32" else "sort_demo")

MAX_N_INSERT = 1024
MAX_N_QUICK = 1_000_000

ROUNDS = 7
SMALL_N_LIMIT = 64


def build():
    print("configure + build sort_demo (Release)...")
    subprocess.run(["cmake", "-S", str(ROOT), "-B", str(BUILD_DIR),
                    "-DCMAKE_BUILD_TYPE=Debug"], check=True)
    subprocess.run(["cmake", "--build", str(BUILD_DIR),
                    "--target", "sort_demo", "--config", "Debug", "-j"], check=True)


def find_exe():
    for p in (EXE, BUILD_DIR / "Release" / EXE.name):
        if p.exists():
            return p
    return None


def measure_curve(exe, method, max_n, rounds):
    p = subprocess.run([str(exe), method, str(max_n), str(rounds)],
                       capture_output=True, text=True)
    if p.returncode != 0:
        raise RuntimeError(f"{exe} вернул {p.returncode}: {p.stderr.strip()}")
    rows = list(csv.DictReader(p.stdout.splitlines()))
    return [int(r["n"]) for r in rows], [float(r["ns"]) * 1e-9 for r in rows]


def smooth(v, w=5):
    h = w // 2
    return [sum(v[max(0, i - h):i + h + 1]) / len(v[max(0, i - h):i + h + 1]) for i in range(len(v))]


def crossover(common_n, t_ins, t_quick):
    si, sq = smooth(t_ins), smooth(t_quick)
    for i in range(len(common_n)):
        if all(sq[j] <= si[j] for j in range(i, len(common_n))):
            return common_n[i]
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--rebuild", action="store_true", help="пересобрать sort_demo перед замерами")
    ap.add_argument("--out", type=Path, default=ROOT / "bench" / "results_curves")
    ap.add_argument("--no-show", action="store_true", help="только сохранить png, без окна")
    ap.add_argument("--rounds", type=int, default=ROUNDS, help="прогонов на точку (больше -> глаже кривая)")
    args = ap.parse_args()

    if args.rebuild or find_exe() is None:
        build()
    exe = find_exe()
    if exe is None:
        sys.exit(f"не найден исполняемый файл: {EXE}")

    args.out.mkdir(parents=True, exist_ok=True)

    print("замер: сортировка вставками...")
    n_ins, t_ins = measure_curve(exe, "insertion", MAX_N_INSERT, args.rounds)
    print("замер: Хоар...")
    n_q, t_q = measure_curve(exe, "hoare", MAX_N_QUICK, args.rounds)

    rows = []
    for method, ns, ts in (("insertion", n_ins, t_ins), ("hoare", n_q, t_q)):
        for n, t in zip(ns, ts):
            rows.append(dict(method=method, n=n, seconds=f"{t:.9f}", ns_per_elem=round(t * 1e9 / n, 2)))
    with open(args.out / "curves.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
        w.writeheader()
        w.writerows(rows)

    plt.figure(figsize=(8, 5.5))
    plt.loglog(n_ins, t_ins, "o-", ms=3, label="Сортировка вставками")
    c2 = t_ins[-1] / n_ins[-1] ** 2
    plt.loglog(n_ins, [c2 * n ** 2 for n in n_ins], "k--", alpha=0.5, label="~n²")
    plt.xlabel("Число элементов n")
    plt.ylabel("Время, с")
    plt.title("Сортировка вставками: время от числа элементов")
    plt.grid(True, which="both", alpha=0.3)
    plt.legend()
    plt.tight_layout()
    plt.savefig(args.out / "curves_insertion.png", dpi=150)

    plt.figure(figsize=(8, 5.5))
    plt.loglog(n_q, t_q, "s-", ms=3, color="tab:orange", label="Быстрая сортировка (Хоар)")
    cn = t_q[-1] / (n_q[-1] * math.log2(n_q[-1]))
    plt.loglog(n_q, [cn * n * math.log2(n) for n in n_q], "k:", alpha=0.6, label="~n log n")
    plt.xlabel("Число элементов n")
    plt.ylabel("Время, с")
    plt.title("Быстрая сортировка (Хоар): время от числа элементов")
    plt.grid(True, which="both", alpha=0.3)
    plt.legend()
    plt.tight_layout()
    plt.savefig(args.out / "curves_hoare.png", dpi=150)

    d_ins, d_q = dict(zip(n_ins, t_ins)), dict(zip(n_q, t_q))
    common = sorted(set(d_ins) & set(d_q))
    x = crossover(common, [d_ins[n] for n in common], [d_q[n] for n in common])

    plt.figure(figsize=(9, 6))
    plt.loglog(common, [d_ins[n] for n in common], "o-", ms=3, label="Сортировка вставками")
    plt.loglog(common, [d_q[n] for n in common], "s-", ms=3, label="Быстрая сортировка (Хоар)")
    if x:
        plt.axvline(x, color="tab:red", ls="--", alpha=0.7, label=f"Хоар быстрее при n ≳ {x}")
    plt.xlabel("Число элементов n")
    plt.ylabel("Время, с")
    plt.title("Вставки и Хоар: время от числа элементов")
    plt.grid(True, which="both", alpha=0.3)
    plt.legend()
    plt.tight_layout()
    plt.savefig(args.out / "curves.png", dpi=150)

    small = [n for n in common if n <= SMALL_N_LIMIT]
    plt.figure(figsize=(8, 5.5))
    plt.plot(small, [d_ins[n] * 1e6 for n in small], "o-", ms=3, label="Сортировка вставками")
    plt.plot(small, [d_q[n] * 1e6 for n in small], "s-", ms=3, label="Быстрая сортировка (Хоар)")
    plt.xlabel("Число элементов n")
    plt.ylabel("Время, мкс")
    plt.title(f"Малые массивы (n ≤ {SMALL_N_LIMIT})")
    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.tight_layout()
    plt.savefig(args.out / "curves_small_n.png", dpi=150)

    if x:
        print(f"\nХоар (без вставок) быстрее вставок начиная с n ~ {x}")
    else:
        print(f"\nХоар не обогнал вставки до n = {common[-1]}")
    print(f"графики: {args.out}\nданные: {args.out / 'curves.csv'}")

    if not args.no_show:
        plt.show()


if __name__ == "__main__":
    main()
