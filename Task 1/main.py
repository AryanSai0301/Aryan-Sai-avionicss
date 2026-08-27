import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation


# ------------------------------------------------------------
# 1. Load the depth data
# ------------------------------------------------------------

data = pd.read_csv("Depth Data.csv")

# Check that the required columns exist
required_columns = ["Point", "Depth (m)"]

if not all(column in data.columns for column in required_columns):
    raise ValueError(
        "The CSV file must contain 'Point' and 'Depth (m)' columns."
    )


# ------------------------------------------------------------
# 2. Clean the sensor data
# ------------------------------------------------------------

# Convert depth readings to numbers.
# Invalid readings become NaN.
data["Depth (m)"] = pd.to_numeric(
    data["Depth (m)"],
    errors="coerce"
)

# The sensor readings at these points are known to be corrupted.
corrupted_points = [151, 276]

data.loc[
    data["Point"].isin(corrupted_points),
    "Depth (m)"
] = np.nan

# Replace missing/corrupted readings using interpolation.
data["Depth (m)"] = data["Depth (m)"].interpolate()

# Check that no missing values remain.
if data["Depth (m)"].isna().any():
    raise ValueError(
        "Some depth readings could not be repaired."
    )


# ------------------------------------------------------------
# 3. Reduce random sensor noise
# ------------------------------------------------------------

# A 7-point moving average smooths short-term random noise.
# The sensor records one measurement every second,
# so this represents approximately a 7-second window.

data["Smoothed Depth (m)"] = (
    data["Depth (m)"]
    .rolling(
        window=7,
        center=True
    )
    .mean()
)

# Fill the edges of the smoothed data.
data["Smoothed Depth (m)"] = (
    data["Smoothed Depth (m)"]
    .bfill()
    .ffill()
)


# ------------------------------------------------------------
# 4. Create the depth-time graph
# ------------------------------------------------------------

fig, ax = plt.subplots(figsize=(12, 6))

ax.plot(
    data["Point"],
    data["Depth (m)"],
    label="Cleaned sensor data",
    alpha=0.4
)

ax.plot(
    data["Point"],
    data["Smoothed Depth (m)"],
    label="Smoothed data",
    linewidth=2
)

ax.set_xlabel("Time (seconds)")
ax.set_ylabel("Depth (m)")
ax.set_title("Ship Depth Over Time")

ax.grid(True)
ax.legend()

plt.tight_layout()

# Save the completed graph.
plt.savefig(
    "depth_graph.png",
    dpi=150
)


# ------------------------------------------------------------
# 5. Animate the depth graph
# ------------------------------------------------------------

fig_animation, ax_animation = plt.subplots(
    figsize=(12, 6)
)

ax_animation.set_xlim(
    data["Point"].min(),
    data["Point"].max()
)

ax_animation.set_ylim(
    data["Smoothed Depth (m)"].min() - 5,
    data["Smoothed Depth (m)"].max() + 5
)

ax_animation.set_xlabel("Time (seconds)")
ax_animation.set_ylabel("Depth (m)")
ax_animation.set_title("Animated Ship Depth")

ax_animation.grid(True)

line, = ax_animation.plot(
    [],
    [],
    linewidth=2,
    label="Smoothed depth"
)

ax_animation.legend()


def update(frame):
    """Add one new depth measurement to the graph."""

    x = data["Point"].iloc[:frame + 1]
    y = data["Smoothed Depth (m)"].iloc[:frame + 1]

    line.set_data(x, y)

    return line,


animation = FuncAnimation(
    fig_animation,
    update,
    frames=len(data),
    interval=1000,       # One new point every second
    blit=True,
    repeat=False
)


# Save the animation as a GIF.
animation.save(
    "depth_animation.gif",
    writer="pillow",
    fps=1
)

print("Task 1 completed successfully.")
print("Graph saved as: depth_graph.png")
print("Animation saved as: depth_animation.gif")

plt.show()