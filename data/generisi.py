import csv, random

random.seed(42)  # isti podaci pri svakom pokretanju
for n in (1000, 10000, 100000):
    with open(f"takmicari_{n}.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["id", "ime", "bodovi"])
        for i in range(1, n + 1):
            w.writerow([i, f"Takmicar{i}", random.randint(0, 10000)])