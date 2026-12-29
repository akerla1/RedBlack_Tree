import csv, os, random

os.chdir(os.path.dirname(os.path.abspath(__file__)))  # CSV ide u data/

random.seed(42)  # isti podaci pri svakom pokretanju
for n in (1000, 10000, 50000, 100000):
    with open(f"takmicari_{n}.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["id", "ime", "bodovi"])
        for i in range(1, n + 1):
            w.writerow([i, f"Takmicar{i}", random.randint(0, 10000)])