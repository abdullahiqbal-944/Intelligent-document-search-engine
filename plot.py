import pandas as pd, matplotlib; matplotlib.use("Agg"); import matplotlib.pyplot as plt
d = pd.read_csv("results/benchmark_results.csv")
m = d.groupby(["approach","docs","query"])[["build_ms","insert_ms","search_us","bytes"]].median().reset_index()
m.to_csv("results/comparison_summary.csv", index=False)
for col in ["build_ms","insert_ms","search_us","bytes"]:
    t = m[m["query"]=="w15000"].pivot(index="docs", columns="approach", values=col)
    t.plot(marker="o", logx=True, logy=True, title=col + " (median, rare word)"); plt.savefig(f"results/{col}.png", dpi=120); plt.close()
