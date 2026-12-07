# Сравнение аппроксимаций аэродинамических характеристик МС-21 с точками,
# снятыми (оцифрованными) с графиков методических указаний: Рис.3 Cy(alpha)
# крейсерской конфигурации и Рис.4 поляра Cx(Cy) при M = 0.4.
import numpy as np
import matplotlib.pyplot as plt

alpha_pts = [-4, 2, 4, 6, 8, 10, 11, 12, 13, 14, 15, 16, 18, 20]
cy_pts = [-0.168, 0.500, 0.724, 0.949, 1.164, 1.369, 1.453, 1.537, 1.593, 1.612,
          1.584, 1.509, 1.407, 1.383]

polar_cy = [0.05, 0.10, 0.15, 0.20, 0.25, 0.30, 0.35, 0.40, 0.45, 0.50, 0.55,
            0.60, 0.65, 0.70, 0.75, 0.80, 0.85, 0.90, 1.00]
polar_cx = [0.0260, 0.0254, 0.0252, 0.0250, 0.0250, 0.0254, 0.0258, 0.0265,
            0.0277, 0.0290, 0.0308, 0.0327, 0.0352, 0.0383, 0.0417, 0.0454,
            0.0496, 0.0542, 0.0637]

LINE_COLOR = "#2f5f8a"
MARK_COLOR = "#c9622a"
plt.rcParams.update({"font.size": 11, "axes.grid": True, "grid.color": "#dddddd",
                     "axes.edgecolor": "#888888"})

fig, (a1, a2) = plt.subplots(1, 2, figsize=(11, 4.5))

a = np.linspace(-4, 14, 50)
a1.plot(a, 0.28 + 0.11 * a, color=LINE_COLOR, linewidth=2,
        label="Cy = 0.28 + 0.11·α")
a1.scatter(alpha_pts, cy_pts, color=MARK_COLOR, s=20, zorder=3,
           label="точки с Рис.3 методички")
a1.axhline(1.6, color="#888888", linestyle=":", linewidth=1)
a1.text(-3.5, 1.63, "Cy max ≈ 1.6, αкр = 14°", fontsize=9, color="#555555")
a1.set_xlabel("α, град")
a1.set_ylabel("Cy")
a1.set_title("Cy(α), крейсерская конфигурация")
a1.legend(loc="lower right")

cy = np.linspace(0, 1.6, 100)
a2.plot(0.025 + 0.06 * (cy - 0.2) ** 2, cy, color=LINE_COLOR, linewidth=2,
        label="Cx = 0.025 + 0.06·(Cy − 0.2)²")
a2.scatter(polar_cx, polar_cy, color=MARK_COLOR, s=20, zorder=3,
           label="точки с Рис.4 (M = 0.4)")
a2.set_xlabel("Cx")
a2.set_ylabel("Cy")
a2.set_title("Поляра Cx(Cy)")
a2.legend(loc="lower right")

fig.tight_layout()
fig.savefig("plot_approximations.png", dpi=150)
print("Готово: plot_approximations.png")
