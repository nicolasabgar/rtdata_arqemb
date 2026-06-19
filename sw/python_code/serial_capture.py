import serial
import time
import collections
import matplotlib.pyplot as plt
import matplotlib.animation as animation

# Configurações da porta
PORT = 'COM17'        
BAUDRATE = 250000      
TIMEOUT = 0.1          # Um timeout menor evita travamentos longos

max_points = 100
# Usando deque para manter o tamanho fixo automaticamente (efeito de "scroll")
x_data = list(range(max_points))
y_data = collections.deque([0] * max_points, maxlen=max_points)

# Configuração do gráfico
fig, ax = plt.subplots()
line, = ax.plot(x_data, list(y_data), color='b')
ax.set_xlim(0, max_points - 1)
ax.set_ylim(0, 4100)

tx = ax.text(0.02, 0.95, "", transform=ax.transAxes, verticalalignment='top', 
             bbox=dict(boxstyle='round', facecolor='wheat', alpha=0.5))

# Variáveis de controle de taxa
contador_bytes = 0
tempo_inicial = time.time()
taxa_atual = 0.0

# Abre a conexão serial
ser = serial.Serial(PORT, BAUDRATE, timeout=TIMEOUT)
time.sleep(2) # Aguarda reset do hardware

def update(frame):
    global contador_bytes, tempo_inicial, taxa_atual
    
    # 1. MUDADO PARA 'while': Limpa todo o buffer acumulado na serial de uma vez só
    while ser.in_waiting > 0:
        linha = ser.readline()
        
        # Verifica se o pacote está completo (2 bytes de dados + '\n')
        if len(linha) == 3 and linha[-1] == ord('\n'):
            contador_bytes += len(linha) # Soma apenas aqui para precisão
            
            byte_alto = linha[0]
            byte_baixo = linha[1]
            
            # Reconstrói o valor original de 16 bits (0 a 4095)
            valor_original = (byte_alto << 8) | byte_baixo
            
            # Adiciona o valor correto e inteiro no gráfico
            y_data.append(valor_original)

    # Atualiza a linha do gráfico fora do loop serial
    line.set_ydata(list(y_data))
        
    tempo_atual = time.time()
    dt = tempo_atual - tempo_inicial
    if dt >= 1.0:
        # taxa_atual em Bytes por segundo
        taxa_atual = contador_bytes / dt
        contador_bytes = 0
        tempo_inicial = tempo_atual
        
        # Como cada ponto do gráfico consome 3 bytes na serial, 
        # a taxa de amostragem em Hz real é (Bytes por segundo / 3)
        hz_real = taxa_atual / 3
        
        tx.set_text(f"Amostragem: {hz_real:.1f} Hz | Período: {(1000/hz_real if hz_real > 0 else 0):.3f} ms")

    return line, tx

ani = animation.FuncAnimation(fig, update, interval=10, blit=True, cache_frame_data=False)

try:
    plt.show()
except KeyboardInterrupt:
    print("Finalizando...")
finally:
    ser.close() # Garante que a porta será fechada ao sair