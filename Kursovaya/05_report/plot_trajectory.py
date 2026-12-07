import csv
import matplotlib.pyplot as plt

def load(path):
    rows = []
    with open(path) as f:
        reader = csv.DictReader(f)
        for r in reader:
            rows.append({k: float(v) for k, v in r.items()})
    return rows

RESULTS = "../04_solver/results/"
data = load(RESULTS + "trajectory_fuel.csv")
data_t = load(RESULTS + "trajectory_time.csv")

V = [r["velocity_kmh"] for r in data]
H = [r["altitude"] for r in data]
L = [r["distance"] / 1000.0 for r in data]
alpha = [r["alpha"] for r in data]
fuel = [r["fuel"] for r in data]

LINE_COLOR = "#2f5f8a"
MARK_COLOR = "#c9622a"

plt.rcParams.update({
    "font.size": 11,
    "axes.edgecolor": "#888888",
    "axes.grid": True,
    "grid.color": "#dddddd",
    "grid.linewidth": 0.6,
})

fig, ax = plt.subplots(figsize=(7, 5))
ax.plot(V, H, color=LINE_COLOR, linewidth=2, label="критерий: минимум топлива")
ax.scatter(V, H, color=MARK_COLOR, s=14, zorder=3)
ax.plot([r["velocity_kmh"] for r in data_t], [r["altitude"] for r in data_t], color=MARK_COLOR,
        linewidth=1, linestyle="--", label="критерий: минимум времени")
ax.annotate("S0", (V[0], H[0]), textcoords="offset points", xytext=(6, 6))
ax.annotate("Sк", (V[-1], H[-1]), textcoords="offset points", xytext=(-18, -4))
ax.legend(loc="upper left")
ax.set_xlabel("Скорость V, км/ч")
ax.set_ylabel("Высота H, м")
ax.set_title("Оптимальная программная траектория МС-21 (вариант 5)")
fig.tight_layout()
fig.savefig("plot_trajectory_HV.png", dpi=150)
plt.close(fig)

fig, ax = plt.subplots(figsize=(7, 4))
ax.plot(L, alpha, color=LINE_COLOR, linewidth=2)
ax.scatter(L, alpha, color=MARK_COLOR, s=14, zorder=3)
ax.set_xlabel("Дальность L, км")
ax.set_ylabel("Угол атаки α, град")
ax.set_title("Изменение угла атаки по дальности")
fig.tight_layout()
fig.savefig("plot_alpha_L.png", dpi=150)
plt.close(fig)

fig, ax = plt.subplots(figsize=(7, 4))
ax.plot(L, H, color=LINE_COLOR, linewidth=2)
ax.scatter(L, H, color=MARK_COLOR, s=14, zorder=3)
ax.set_xlabel("Дальность L, км")
ax.set_ylabel("Высота H, м")
ax.set_title("Высота полета по дальности")
fig.tight_layout()
fig.savefig("plot_H_L.png", dpi=150)
plt.close(fig)

fig, ax = plt.subplots(figsize=(7, 4))
ax.plot(L, fuel, color=LINE_COLOR, linewidth=2)
ax.scatter(L, fuel, color=MARK_COLOR, s=14, zorder=3)
ax.set_xlabel("Дальность L, км")
ax.set_ylabel("Расход топлива, кг")
ax.set_title("Расход топлива по дальности")
fig.tight_layout()
fig.savefig("plot_fuel_L.png", dpi=150)
plt.close(fig)

print("Готово: 4 графика сохранены.")
