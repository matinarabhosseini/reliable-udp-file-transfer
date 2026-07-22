import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("cwnd.csv")

fast_rt_times = []
fast_rt_cwnds = []

with open("events.log", "r") as f:
    for line in f:
        if "Fast Retransmit" in line:
            parts = line.split()
            time_ms = float(parts[0])
            fast_rt_times.append(time_ms)

for t in fast_rt_times:
    closest_row = df.iloc[(df['Time_ms'] - t).abs().argsort()[:1]]
    fast_rt_cwnds.append(closest_row['cwnd'].values[0])

plt.figure(figsize=(10, 5))
plt.plot(df['Time_ms'], df['cwnd'], marker='o', linestyle='-', color='b', label='Cwnd')
plt.scatter(fast_rt_times, fast_rt_cwnds, color='r', s=100, zorder=5, label='Fast Retransmit')
plt.title("Cwnd over Time with Fast Recovery")
plt.xlabel("Time (ms)")
plt.ylabel("Congestion Window (Packets)")
plt.grid(True)
plt.legend()
plt.savefig("cwnd_bonus.png")
print("Plot saved as cwnd_bonus.png")
