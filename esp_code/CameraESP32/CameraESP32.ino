#include <WiFi.h>
#include <WebServer.h>
#include "esp_camera.h"
// ESP32-CAM AI Thinker com OV2640; câmera conectada pelo cabo flat.
const int CAM_PWDN = 32;
const int CAM_XCLK = 0, CAM_SIOD = 26, CAM_SIOC = 27;
const int CAM_D0 = 5, CAM_D1 = 18, CAM_D2 = 19, CAM_D3 = 21;
const int CAM_D4 = 36, CAM_D5 = 39, CAM_D6 = 34, CAM_D7 = 35;
const int CAM_VSYNC = 25, CAM_HREF = 23, CAM_PCLK = 22;

// Entra na rede criada pelo ESP32 do carro, com IP fixo usado pela página do carro e pelo VETRA.
const char* SSID = "CarroESP32";
const char* SENHA = "12345678";
const IPAddress IP(192, 168, 4, 200), GATEWAY(192, 168, 4, 1), MASCARA(255, 255, 255, 0);

WebServer server(80);

const char PAGINA[] = R"html(<!doctype html><html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Câmera · VETRA</title><style>
:root{color-scheme:light;--bg:#f3f4ee;--card:#fffefa;--ink:#203e35;--muted:#61756c;--line:#dce3d9;--green:#17634e}*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:15px system-ui,-apple-system,sans-serif}button,input{font:inherit}button,a,input{outline-offset:5px}button{cursor:pointer;touch-action:manipulation}button:focus-visible,a:focus-visible,input:focus-visible{outline:3px solid #bd821c}a{color:var(--green)}.wrap{max-width:1080px;margin:auto;padding:30px 24px}.top{display:flex;align-items:center;justify-content:space-between;gap:16px;border-bottom:1px solid var(--line);padding-bottom:22px}.brand{font-size:23px;font-weight:800;letter-spacing:3px}.brand small{display:block;font-size:10px;letter-spacing:2px;color:var(--muted);margin-top:4px}.tag{border:1px solid var(--line);border-radius:24px;padding:8px 12px;font-size:12px}.intro{margin:32px 0 24px}.eyebrow{font-size:11px;letter-spacing:2px;text-transform:uppercase;color:var(--green);font-weight:700}h1{font-size:clamp(28px,5vw,40px);letter-spacing:-1.5px;margin:8px 0}h2{font-size:18px;margin:0}p{line-height:1.6}.muted{color:var(--muted)}.intro p{margin:0}.layout{display:grid;grid-template-columns:360px 1fr;gap:22px;align-items:start}.card{background:var(--card);border:1px solid var(--line);border-radius:20px;overflow:hidden}.head{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:22px;border-bottom:1px solid var(--line)}.number{font-size:11px;color:var(--muted);letter-spacing:1px}.body{padding:22px}.hint{font-size:12px;color:var(--muted);line-height:1.7}.drive-status{display:flex;align-items:center;gap:8px;font-size:13px}.dot{height:7px;width:7px;border-radius:50%;background:var(--green)}#cruz{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;max-width:290px;margin:24px auto}.direction{height:76px;border:1px solid var(--line);border-radius:16px;background:#f0f3eb;color:var(--ink);font-size:26px;display:grid;place-content:center;gap:3px}.direction small{font-size:10px;font-weight:600}.direction:hover{background:#e3eadc}.direction.on{background:var(--green);border-color:var(--green);color:white;box-shadow:0 4px 12px #17634e30}.direction.stop{background:#fbece6;color:#9a3928;border-color:#f0d1c6}.servo{border-top:1px solid var(--line);padding-top:22px}.servo label{font-size:13px;font-weight:650}.servo input{display:block;width:100%;margin:22px 0 12px;accent-color:var(--green);min-height:30px}.scale{display:flex;justify-content:space-between;font-size:11px;color:var(--muted)}.preview{aspect-ratio:4/3;position:relative;background:#e8ede3;display:grid;place-items:center;overflow:hidden}.preview img{width:100%;height:100%;object-fit:contain;position:absolute;inset:0}.empty{text-align:center;color:var(--muted);padding:25px}.empty svg{display:block;width:46px;height:46px;margin:0 auto 16px;color:#6c8975}.empty b{display:block;font-size:16px;color:var(--ink);margin-bottom:6px}.empty span{font-size:12px}.capture-footer{padding:20px 22px}.primary{display:flex;align-items:center;justify-content:center;gap:10px;min-height:50px;padding:12px 22px;background:var(--green);color:white;border:0;border-radius:12px;font-weight:650;width:100%}.primary:hover{background:#104d3c}.primary svg{width:20px;height:20px}.feedback{min-height:20px;font-size:12px;color:var(--muted);margin:12px 0 0}.foot{display:flex;justify-content:space-between;gap:16px;font-size:11px;color:var(--muted);margin-top:24px;padding-top:18px;border-top:1px solid var(--line)}.camera-only{max-width:760px}.camera-only .intro{margin-top:28px}[hidden]{display:none!important}@media(max-width:760px){.wrap{padding:20px 16px}.layout{grid-template-columns:1fr}.intro{margin-top:26px}.head,.body{padding:18px}.direction{height:70px}#cruz{margin:20px auto}.foot{flex-wrap:wrap}.tag{font-size:10px}h1{letter-spacing:-1px}} 
</style></head><body>
<main class="wrap camera-only"><header class="top"><div class="brand">VETRA<small>EXPLORAR · OBSERVAR · CUIDAR</small></div><span class="tag">Câmera do robô</span></header>
<div class="intro"><span class="eyebrow">Um olhar mais perto</span><h1>Observe cada detalhe.</h1><p class="muted">Capture uma imagem do que está à frente do robô.</p></div><section class="card" aria-labelledby="capture-title">
<div class="head"><h2 id="capture-title">Visão da câmera</h2><span class="number">640 × 480</span></div>
<div class="preview"><div class="empty" id="placeholder"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.5" aria-hidden="true"><path d="M8 5 9.5 3h5L16 5h4a1 1 0 0 1 1 1v13a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V6a1 1 0 0 1 1-1Z"/><circle cx="12" cy="12" r="4"/></svg><b>Um novo ponto de vista.</b><span>Toque em capturar para ver a imagem.</span></div><img id="foto" alt="Última imagem capturada pela câmera do robô" hidden></div>
<div class="capture-footer"><button class="primary" id="capturar"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.5" aria-hidden="true"><path d="M8 5 9.5 3h5L16 5h4a1 1 0 0 1 1 1v13a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V6a1 1 0 0 1 1-1Z"/><circle cx="12" cy="12" r="4"/></svg>Capturar imagem</button><p id="erro" class="feedback" role="status" aria-live="polite">Pronta para uma nova captura.</p></div>
</section>
<footer class="foot"><span>VETRA · Inspeção visual</span><span>Rede local · CarroESP32</span></footer></main>
<script>
const foto = document.getElementById('foto'), erro = document.getElementById('erro');
const placeholder = document.getElementById('placeholder');
foto.onload = () => {
  foto.hidden = false;
  placeholder.hidden = true;
  erro.textContent = 'Imagem capturada. Toque no botão para atualizar.';
};
foto.onerror = () => {
  foto.hidden = true;
  placeholder.hidden = false;
  erro.textContent = 'Câmera indisponível. Confira a alimentação e a rede e tente novamente.';
};
document.getElementById('capturar').onclick = () => {
  erro.textContent = 'Capturando imagem…';
  foto.src = '/capture' + '?t=' + Date.now();
};
</script></body></html>)html";

void capturar() {
  camera_fb_t* frame = esp_camera_fb_get();
  if (!frame) {
    server.send(500, "text/plain", "Falha ao capturar imagem");
    return;
  }

  server.setContentLength(frame->len);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "image/jpeg", "");
  server.sendContent(reinterpret_cast<const char*>(frame->buf), frame->len);
  esp_camera_fb_return(frame);
}

void setup() {
  Serial.begin(115200);
  Serial.println("ESP32-CAM AI Thinker / OV2640: JPEG, VGA");

  camera_config_t config = {};
  config.pin_pwdn = CAM_PWDN;
  config.pin_reset = -1;
  config.pin_xclk = CAM_XCLK;
  config.pin_sccb_sda = CAM_SIOD;
  config.pin_sccb_scl = CAM_SIOC;
  config.pin_d0 = CAM_D0;
  config.pin_d1 = CAM_D1;
  config.pin_d2 = CAM_D2;
  config.pin_d3 = CAM_D3;
  config.pin_d4 = CAM_D4;
  config.pin_d5 = CAM_D5;
  config.pin_d6 = CAM_D6;
  config.pin_d7 = CAM_D7;
  config.pin_vsync = CAM_VSYNC;
  config.pin_href = CAM_HREF;
  config.pin_pclk = CAM_PCLK;
  config.xclk_freq_hz = 20000000;
  config.ledc_timer = LEDC_TIMER_0;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_VGA;
  config.jpeg_quality = 12;
  config.fb_count = 1;
  if (!psramFound()) {
    Serial.println("PSRAM nao encontrada; confira a placa selecionada e a alimentacao");
    while (true) delay(1000);
  }
  config.fb_location = CAMERA_FB_IN_PSRAM;
  esp_err_t erro = esp_camera_init(&config);
  if (erro != ESP_OK) {
    Serial.printf("Falha ao iniciar a câmera: 0x%x\n", erro);
    while (true) delay(1000);
  }

  WiFi.mode(WIFI_STA);
  WiFi.config(IP, GATEWAY, MASCARA);
  WiFi.begin(SSID, SENHA);  // o core reconecta sozinho se o carro reiniciar
  Serial.print("Conectando à rede ");
  Serial.print(SSID);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print('.');
  }
  Serial.print(" ok: http://");
  Serial.println(WiFi.localIP());

  server.on("/", [] {
    server.send(200, "text/html; charset=utf-8", PAGINA);
  });
  server.on("/capture", capturar);
  server.begin();
}

void loop() {
  server.handleClient();
}
