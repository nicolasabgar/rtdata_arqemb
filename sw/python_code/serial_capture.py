import serial
import time
import collections
import random
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import time

# Configure the port settings
PORT = 'COM17'        # Change to your actual port (e.g., '/dev/ttyUSB0' on Linux)
BAUDRATE = 115200      # Match the baud rate of your connected hardware
TIMEOUT = 1          # Stop blocking if no data arrives within 1 second

max_points = 100
y_data = collections.deque([0] * max_points, maxlen=max_points)

plt.ion() # Interactive mode on
fig, ax = plt.subplots()
x, y = [], []
line, = ax.plot(x, y)

ax.set_xlim(0, max_points)
ax.set_ylim(0, 270)

tx = ax.text(0.02, 0.95, "", transform=ax.transAxes, verticalalignment='top', 
             bbox=dict(boxstyle='round', facecolor='wheat', alpha=0.5))

contador_bytes = 0
tempo_inicial = time.time()
taxa_atual = 0.0

i = 0


# Establish connection
with serial.Serial(PORT, BAUDRATE, timeout=TIMEOUT) as ser:
    time.sleep(2) # Give hardware (like Arduino) time to reset after plug-in
    

    while 1:
        if ser.in_waiting > 0: 
            raw_data = ser.read(1)
            contador_bytes += 1
            
            if i >= max_points:
                i = 0
                x.clear()
                y.clear()

            tempo_atual = time.time()
            if tempo_atual - tempo_inicial >= 1.0:
                dt = tempo_atual - tempo_inicial
                taxa_atual = contador_bytes / dt
                
                contador_bytes = 0
                tempo_inicial = tempo_atual

            tx.set_text(f"Taxa: {taxa_atual:.1f} B/s (Hz)")

            x.append(i)
            y.append(int.from_bytes(raw_data, byteorder='big'))
            if i == max_points - 1:
                line.set_xdata(x)
                line.set_ydata(y)
                plt.pause(0.001)
            i += 1




