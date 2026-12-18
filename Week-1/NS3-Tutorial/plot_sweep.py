
import pandas as pd
import matplotlib.pyplot as plt

# Read sweep results
df = pd.read_csv("sweep.csv")

# 1. Offered load vs Goodput
plt.figure()
plt.plot(df["offered_mbps"], df["goodput_mbps"], marker="o")
plt.xlabel("Offered Load (Mbps)")
plt.ylabel("Goodput (Mbps)")
plt.title("Offered Load vs Goodput")
plt.grid(True)
plt.savefig("offered_load_vs_goodput.png", dpi=300, bbox_inches="tight")
plt.close()

# 2. Offered load vs Link Throughput
plt.figure()
plt.plot(df["offered_mbps"], df["link0_mbps"], marker="o", label="Link 0")
plt.plot(df["offered_mbps"], df["link1_mbps"], marker="s", label="Link 1")
plt.xlabel("Offered Load (Mbps)")
plt.ylabel("Throughput (Mbps)")
plt.title("Offered Load vs Link Throughput")
plt.legend()
plt.grid(True)
plt.savefig("offered_load_vs_throughput.png", dpi=300, bbox_inches="tight")
plt.close()

# 3. Offered load vs Packet Loss
plt.figure()
plt.plot(df["offered_mbps"], df["loss_pct"], marker="o")
plt.xlabel("Offered Load (Mbps)")
plt.ylabel("Packet Loss (%)")
plt.title("Offered Load vs Packet Loss")
plt.grid(True)
plt.savefig("offered_load_vs_loss.png", dpi=300, bbox_inches="tight")
plt.close()

# 4. Offered load vs Link Utilization and MLU
plt.figure()
plt.plot(df["offered_mbps"], df["util0"], marker="o", label="Link 0 Utilization")
plt.plot(df["offered_mbps"], df["util1"], marker="s", label="Link 1 Utilization")
plt.plot(df["offered_mbps"], df["mlu"], marker="^", label="MLU")
plt.xlabel("Offered Load (Mbps)")
plt.ylabel("Utilization")
plt.title("Offered Load vs Link Utilization and MLU")
plt.legend()
plt.grid(True)
plt.savefig("offered_load_vs_utilization.png", dpi=300, bbox_inches="tight")
plt.close()

print("All four plots generated successfully.")

