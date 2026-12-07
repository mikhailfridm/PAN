# ДЗ ПАН: оптимальная программная траектория ЛА (вариант 5, МС-21)

Условие варианта и графики из методички лежат в `00_zadanie/`.

## Структура

| Папка | Что внутри |
|---|---|
| `00_zadanie` | условие варианта 5, таблица вариантов, графики МС-21 |
| `01_atmosphere`, `02_aerodynamics`, `03_engine` | промежуточные этапы: модели атмосферы, аэродинамики, тяги |
| `04_solver` | итоговая программа (метод динамического программирования) |
| `05_report` | отчет `.docx` и скрипты, которые его собирают |

Классы программы `04_solver/main.cpp` повторяют план ДЗ из семинара 6:
`Environment`, `Aircraft`, `TrajectoryPoint`, `Trajectory`, `DynamicProgrammingSolver`.
Методы из задач 9–10 семинара 6: `Aircraft::loadFromFile`, `Environment::loadAtmosphereTable`,
`Trajectory::saveToCSV`, `Trajectory::generatePlotScript`, `Trajectory::saveReport`,
`DynamicProgrammingSolver::saveOptimizationInfo`.

## Запуск

```
cd 04_solver
g++ -std=c++17 -O2 -o solver main.cpp
./solver
```

Программа читает `aircraft_params.txt` и `atmosphere.csv` и пишет в `results/`:

- `trajectory_fuel.csv`, `trajectory_time.csv` — траектории по двум критериям;
- `report_*.txt` — время, топливо, дальность, средняя скорость;
- `optimization_*.txt` — матрица минимальных стоимостей J и матрица направлений;
- `plot_*.gp` — скрипты gnuplot: `cd results && gnuplot plot_fuel.gp` создает `plot_trajectory_fuel.png`.

## Отчет

```
cd 05_report
python3 plot_trajectory.py
python3 plot_approximations.py
python3 plot_blockscheme.py
python3 build_report.py
```

Нужны `matplotlib`, `numpy`, `python-docx`. Скрипты берут данные из `04_solver/results/`.

## Результат

Обе оптимальные траектории (по топливу и по времени) совпадают: разгон на 300 м до 500 км/ч,
затем подъем на 500 км/ч до 6000 м. Время маневра 352.8 с, расход топлива 722.6 кг,
дальность 47.9 км.
