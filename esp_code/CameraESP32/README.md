# Câmera na ESP32-CAM

Firmware para **ESP32-CAM AI Thinker com OV2640 e PSRAM**. A câmera já fica conectada pelo cabo flat; remova a OV7670 e suas ligações antigas. Outras placas ESP-CAM podem ter pinagem diferente: confirme o modelo antes de ligar periféricos.

Selecione **AI Thinker ESP32-CAM** no Arduino IDE, com o core **esp32:esp32 2.0.17**. O core já inclui `esp_camera`, sem biblioteca extra. O sketch captura JPEG de 640×480 diretamente do sensor, com um buffer na PSRAM. Se a PSRAM ou a câmera não inicializar, o erro aparece no Monitor Serial a **115200 baud**.

A câmera **não cria rede própria**: ela entra na rede **CarroESP32** (senha **12345678**) criada pelo ESP32 do carro, com IP fixo **192.168.4.200**. Ligue o carro primeiro; a câmera tenta conectar até conseguir (progresso no Monitor Serial). Com o celular ou PC nessa rede, abra **http://192.168.4.200** e toque em **Capturar imagem**, ou use o botão **📷 Foto** da página do carro. A imagem crua fica em **http://192.168.4.200/capture**, que é o endereço usado pelo VETRA (`POST /api/classification/camera`).

## Como gravar sem USB

A ESP32-CAM precisa de uma **base ESP32-CAM-MB com USB**, compatível com a placa, ou de um **adaptador USB–TTL/serial** (FTDI, CP2102 ou CH340) com **sinais TX/RX de 3,3 V**. Não use uma porta RS-232 nem TX de 5 V. O jumper de alguns adaptadores muda apenas a alimentação: confira também a tensão dos sinais.

Com um adaptador USB–serial, faça as ligações com tudo desligado:

| Adaptador / fonte | ESP32-CAM |
|---|---|
| TX (lógica 3,3 V) | U0R / GPIO 3 |
| RX (lógica 3,3 V) | U0T / GPIO 1 |
| GND | GND |
| Fonte regulada 5 V | 5V |
| GND da placa | GPIO 0, apenas durante a gravação |

Use alimentação estável de **5 V, com capacidade de pelo menos 1 A**, no pino 5V; não coloque 5 V no pino 3V3. Muitos adaptadores não conseguem alimentar a câmera de forma confiável. Com fonte externa, una os GNDs e deixe o VCC do adaptador desconectado, evitando ligar duas saídas de alimentação entre si.

1. Ligue GPIO 0 ao GND e alimente a placa.
2. Selecione a placa e a porta do adaptador no Arduino IDE; envie `CameraESP32.ino`. Se ficar em “Connecting...”, pressione e solte **RST** mantendo GPIO 0 no GND.
3. Depois do upload, retire a ligação GPIO 0–GND e pressione **RST** para executar o programa. GPIO 0 também é o clock da câmera: não deixe esse jumper conectado.
4. Abra o Monitor Serial a 115200 baud para ver o endereço e possíveis erros. Se o upload falhar, tente velocidade de 115200 baud.

A base ESP32-CAM-MB substitui a fiação do adaptador; siga o procedimento de BOOT/IO0 e RST da sua base, pois nem todas entram automaticamente no modo de gravação.

Pelo terminal, na raiz do projeto (`VETRA_ROBOT/`):

```bash
arduino-cli compile --fqbn esp32:esp32:esp32cam --build-path /tmp/build-camera-esp32cam esp_code/CameraESP32
arduino-cli board list
arduino-cli upload --port /dev/ttyUSB0 --fqbn esp32:esp32:esp32cam --input-dir /tmp/build-camera-esp32cam esp_code/CameraESP32
```

Troque `/dev/ttyUSB0` pela porta do seu adaptador. O procedimento do GPIO 0 e RST também vale para esses comandos. Depois de gravar, a placa funciona só com alimentação: o USB–serial é necessário para gravação e diagnóstico serial.

## Teste inicial

Teste primeiro com o carro ligado (para a rede existir) e apenas a ESP32-CAM e sua alimentação. Confira se a página entrega uma foto e se novas capturas funcionam. Reinicializações ou mensagens de brownout costumam indicar alimentação inadequada; não desative essa proteção para mascarar o problema.

A pinagem configurada é a da AI Thinker: PWDN=32, RESET=-1, XCLK=0, SIOD=26, SIOC=27, D0–D7=5/18/19/21/36/39/34/35, VSYNC=25, HREF=23, PCLK=22.
