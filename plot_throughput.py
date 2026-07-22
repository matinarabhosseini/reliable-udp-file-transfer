import matplotlib.pyplot as plt

interval_ms = 100
time_bins = []
throughput_bins = []

current_bin = interval_ms
bytes_in_bin = 0
last_ack = 0

with open("events.log", "r") as f:
    for line in f:
        if "ACK received" in line:
            parts = line.split()
            time_ms = float(parts[0])
            ack_num = int(parts[4])
            
            new_bytes = (ack_num - last_ack) * 1024
            last_ack = ack_num
            
            while time_ms > current_bin:
                time_bins.append(current_bin)
                throughput_bins.append((bytes_in_bin / 1048576.0) / (interval_ms / 1000.0))
                current_bin += interval_ms
                bytes_in_bin = 0
                
            bytes_in_bin += new_bytes

time_bins.append(current_bin)
throughput_bins.append((bytes_in_bin / 1048576.0) / (interval_ms / 1000.0))

plt.figure(figsize=(10, 5))
plt.plot(time_bins, throughput_bins, color='g', marker='o')
plt.title("Throughput over Time")
plt.xlabel("Time (ms)")
plt.ylabel("Throughput (MB/s)")
plt.grid(True)
plt.savefig("throughput_plot.png")
print("Plot saved as throughput_plot.png")
