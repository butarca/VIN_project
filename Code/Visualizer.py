"""
Arduino Ultrasonic Scanner - Heatmap Visualizer
pip install pyserial numpy matplotlib
"""

import serial
import numpy as np
import matplotlib.pyplot as plt
import threading
import time

COM_PORT  = "COM5"
BAUD_RATE = 115200
MAX_DIST  = 150
COLORMAP  = "plasma"

data_lock     = threading.Lock()
scan_points   = []
new_data_flag = threading.Event()


def serial_reader():
    ser = serial.Serial(COM_PORT, BAUD_RATE, timeout=2)

    while True:
        line = ser.readline().decode("utf-8").strip()
        if "Ready" in line:
            break

    time.sleep(2)
    ser.write(b"SCAN\n")

    while True:
        line = ser.readline().decode("utf-8").strip()
        if line == "SCAN_START":
            with data_lock:
                scan_points.clear()
        elif line == "SCAN_DONE":
            print(f"Done. {len(scan_points)} points.")
            new_data_flag.set()
        else:
            parts = line.split(",")
            if len(parts) == 3:
                x, y, d = float(parts[0]), float(parts[1]), float(parts[2])
                with data_lock:
                    scan_points.append((x, y, d))
                new_data_flag.set()


def build_heatmap(points):
    pts    = np.array(points)
    x_vals = np.unique(pts[:, 0])
    y_vals = np.unique(pts[:, 1])
    if len(x_vals) < 2 or len(y_vals) < 2:
        return None
    grid = np.full((len(y_vals), len(x_vals)), np.nan)
    xi = {v: i for i, v in enumerate(x_vals)}
    yi = {v: i for i, v in enumerate(y_vals)}
    for x, y, d in pts:
        grid[yi[y], xi[x]] = d
    return grid, x_vals, y_vals


def run_visualizer():
    plt.style.use("dark_background")
    fig, ax = plt.subplots(figsize=(9, 6))
    cbar = None

    def update(_=None):
        nonlocal cbar
        if not new_data_flag.is_set():
            return
        new_data_flag.clear()

        with data_lock:
            pts = list(scan_points)
        if not pts:
            return

        result = build_heatmap(pts)
        if result is None:
            return
        grid, x_vals, y_vals = result

        ax.cla()
        im = ax.imshow(
            np.clip(grid, 0, MAX_DIST),
            origin="lower", aspect="auto",
            extent=[x_vals[0], x_vals[-1], y_vals[0], y_vals[-1]],
            cmap=COLORMAP, vmin=0, vmax=MAX_DIST
        )
        ax.set_xlabel("X (°)")
        ax.set_ylabel("Y (°)")
        ax.set_title(f"Distance Heatmap — {len(pts)} points")
        if cbar is None:
            cbar = fig.colorbar(im, ax=ax, label="Distance (cm)")
        fig.canvas.draw_idle()

    timer = fig.canvas.new_timer(interval=300)
    timer.add_callback(update)
    timer.start()
    plt.show()


if __name__ == "__main__":
    threading.Thread(target=serial_reader, daemon=True).start()
    run_visualizer()
