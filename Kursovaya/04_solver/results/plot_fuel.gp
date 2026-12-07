# Графики оптимальной траектории (минимум расхода топлива)
set encoding utf8
set datafile separator ','
set key autotitle columnhead
set grid
set terminal pngcairo size 1200,900 font 'Arial,10'
set output 'plot_trajectory_fuel.png'
set multiplot layout 2,2 title 'Оптимальная траектория МС-21, минимум расхода топлива'
set title 'Траектория в области V-H'
set xlabel 'V, км/ч'; set ylabel 'H, м'
plot 'trajectory_fuel.csv' using 6:3 with linespoints lw 2 pt 7 ps 0.5 notitle
set title 'Угол атаки'
set xlabel 'L, км'; set ylabel 'alpha, град'
plot 'trajectory_fuel.csv' using ($4/1000):8 with linespoints lw 2 pt 7 ps 0.5 notitle
set title 'Высота полета'
set xlabel 'L, км'; set ylabel 'H, м'
plot 'trajectory_fuel.csv' using ($4/1000):3 with linespoints lw 2 pt 7 ps 0.5 notitle
set title 'Расход топлива'
set xlabel 'L, км'; set ylabel 'Gт, кг'
plot 'trajectory_fuel.csv' using ($4/1000):5 with linespoints lw 2 pt 7 ps 0.5 notitle
unset multiplot
