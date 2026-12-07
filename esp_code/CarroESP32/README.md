# Carro tanque com ESP32

Firmware `CarroESP32.ino` para **ESP32 DevKit** + **L298N** (duas esteiras) + **microservo** que gira o suporte da câmera na horizontal. A câmera é outra placa (`../CameraESP32`), que entra na rede criada por este carro.

Requer o core **esp32:esp32 2.0.17** e a biblioteca **ESP32Servo** (Gerenciador de Bibliotecas).

## Uso

1. Ligue o carro: ele cria a rede **CarroESP32**, senha **12345678**.
2. Ligue a ESP32-CAM: ela entra nessa rede com IP **192.168.4.200**.
3. Conecte o celular (ou o PC com o VETRA) à rede e abra **http://192.168.4.1**.

- ▲ ▼ frente/ré, ◀ ▶ giro no próprio eixo (esteiras em sentidos opostos), ■ para. Tocar de novo na mesma direção também para. Sem comandos por 500 ms (celular desconectado), o carro para sozinho.
- O controle deslizante gira a câmera (0–180°, começa em 90°).
- **📷 Foto** busca a imagem direto da ESP32-CAM (`http://192.168.4.200/capture`). Mostra "Câmera indisponível" se ela não estiver na rede.

Endpoints: `/cmd?d=F|B|L|R|S`, `/servo?a=<graus>`.

## Ligações

| Ligação | GPIO ESP32 |
|---|---:|
| L298N IN1 (esteira esquerda) | 27 |
| L298N IN2 (esteira esquerda) | 26 |
| L298N IN3 (esteira direita) | 25 |
| L298N IN4 (esteira direita) | 33 |
| Servo sinal (fio laranja/amarelo) | 18 |

Mantenha os jumpers ENA/ENB do L298N (velocidade máxima).

**Alimentação:** motores pela fonte do L298N; servo em **5 V** de um regulador externo (nunca no 3V3 da placa); **GND comum** entre ESP32, L298N, servo e fontes. Picos do servo e dos motores podem reiniciar a ESP32 se a fonte for fraca.

## Calibração

- Esteira girando ao contrário: troque os dois fios daquele motor no L298N.
- Suporte batendo no fim de curso: ajuste `SERVO_MIN` / `SERVO_MAX` / `SERVO_CENTRO` no topo do `.ino`. Servo sem alcançar 0–180°: ajuste os pulsos em `servo.attach(SERVO_PINO, 500, 2400)`.
- IP da câmera diferente: altere `CAM_IP`.

## Gravação

Pelo terminal, na raiz do projeto (`VETRA_ROBOT/`):

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 --build-path /tmp/build-carro esp_code/CarroESP32
arduino-cli upload --port /dev/ttyUSB0 --fqbn esp32:esp32:esp32 --input-dir /tmp/build-carro esp_code/CarroESP32
```
