import serial, csv
from datetime import datetime, timedelta
import matplotlib.pyplot as plt
import matplotlib.dates as mdates


PORT = 'COM6'           # сериен порт (където е включено Arduino-то)
BAUD_RATE = 9600        # скорост на комуникация
CSV_FILE = 'sensor_log_dip.csv'   # име на CSV файла, в който ще се записват данните
LOG_INTERVAL = timedelta(seconds=10)   # интервал на логване (същият като при Arduino)


# ФУНКЦИЯ ЗА ЗАПИС НА ДАННИ В CSV
def log_to_csv():
    ser = serial.Serial(PORT, BAUD_RATE, timeout=1)  # отваряне на сериен порт
    with open(CSV_FILE, 'w', newline='') as csvfile: # отваряне на CSV файл за запис
        writer = csv.writer(csvfile)
        # Заглавия на колоните в CSV файла
        writer.writerow([
            'Timestamp',
            'Out_T','Out_H','Out_G','Out_A',
            'In_T','In_H','In_G','In_A'
        ])
        print(f"Logging every {LOG_INTERVAL.seconds}s → {CSV_FILE}")
        last_log = datetime.now() - LOG_INTERVAL

        try:
            while True:
                # четене на ред от серийния порт и декодиране в текст
                line = ser.readline().decode('utf-8').strip()
                # очакват се точно 8 запетаи (9 стойности)
                if line and line.count(',') == 7:
                    now = datetime.now()
                    if now - last_log >= LOG_INTERVAL:
                        # разделяне на стойностите по запетая
                        vals = line.split(',')
                        # запис на текущото време + стойностите
                        writer.writerow([now.isoformat()] + vals)
                        csvfile.flush()  # записване веднага във файла
                        print(f"{now.isoformat()} -> {vals}")
                        last_log = now
        except KeyboardInterrupt:
            # спиране при натискане на Ctrl+C
            print("\nStopped logging.")
        finally:
            ser.close()  # затваряне на серийния порт при изход


# ФУНКЦИЯ ЗА ЧЕТЕНЕ И ВИЗУАЛИЗАЦИЯ ОТ CSV
def plot_from_csv():
    import csv
    from datetime import datetime
    import matplotlib.pyplot as plt
    import matplotlib.dates as mdates
    # --- Променливи за данните (по една за всяка колона) ---
    times, out_t, out_h, out_g, in_t, in_h, in_g = ([] for _ in range(7))

    # --- Четене на CSV файла ---
    with open(CSV_FILE, newline='') as csvfile:
        reader = csv.DictReader(csvfile)
        for row in reader:
            t = datetime.fromisoformat(row['Timestamp'])
            times.append(t)
            out_t.append(float(row['Out_T']))
            out_h.append(float(row['Out_H']))
            out_g.append(int(row['Out_G']))
            in_t.append(float(row['In_T']))
            in_h.append(float(row['In_H']))
            in_g.append(int(row['In_G']))

    # ГРАФИКА 1: Температура и влажност (обща времева ос)
    #  - Лява ос: температура (°C), две линии: Outdoor/Indoor
    #  - Дясна ос: влажност (%), две линии: Outdoor/Indoor
    fig1, ax_temp = plt.subplots()
    # Температура (лява Y-ос)
    ax_temp.plot(times, out_t, label='Outdoor T (°C)')
    ax_temp.plot(times, in_t,  label='Indoor T (°C)')
    ax_temp.set_xlabel('Time')
    ax_temp.set_ylabel('Temperature (°C)')
    ax_temp.xaxis.set_major_formatter(mdates.DateFormatter('%H:%M'))
    ax_temp.set_title('Temperature & Humidity over Time')

    # Влажност (дясна Y-ос)
    ax_hum = ax_temp.twinx()
    ax_hum.plot(times, out_h, label='Outdoor H (%)', linestyle='--')
    ax_hum.plot(times, in_h,  label='Indoor H (%)',  linestyle='--')
    ax_hum.set_ylabel('Humidity (%)')

    # Обединена легенда (взима линиите от двата axis)
    h1, l1 = ax_temp.get_legend_handles_labels()
    h2, l2 = ax_hum.get_legend_handles_labels()
    ax_hum.legend(h1 + h2, l1 + l2, loc='upper right')
    fig1.tight_layout()

    # ГРАФИКА 2: Газови показатели (аналогови стойности ADC)
    #  - Линии: Outdoor/Indoor газови стойности
    fig2, ax_gas = plt.subplots()
    ax_gas.plot(times, out_g, label='Outdoor Gas (ADC)')
    ax_gas.plot(times, in_g,  label='Indoor Gas (ADC)')
    ax_gas.set_xlabel('Time')
    ax_gas.set_ylabel('Gas Level (ADC)')
    ax_gas.xaxis.set_major_formatter(mdates.DateFormatter('%H:%M'))
    ax_gas.set_title('Gas Sensor Readings over Time')
    ax_gas.legend(loc='upper right')
    fig2.tight_layout()
    # Показване на прозорците с графики
    plt.show()


# Main
if __name__ == '__main__':
    import sys
    # Ако стартираме със "python mother_watching.py plot" → визуализиране
    # po подразбиране - логване в CSV
    if 'plot' in sys.argv:
        plot_from_csv()
    else:
        log_to_csv()

