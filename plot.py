import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("cwnd.csv")

plt.figure(figsize=(10, 5))
plt.plot(df['Time_ms'], df['cwnd'], marker='o', linestyle='-', color='b')
plt.title("Cwnd over Time")
plt.xlabel("Time (ms)")
plt.ylabel("Congestion Window (Packets)")
plt.grid(True)
plt.savefig("cwnd_plot.png")
print("Plot saved as cwnd_plot.png")
