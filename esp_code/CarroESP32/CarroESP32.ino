#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <HTTPClient.h>
#include <memory>

// Rede criada pelo ESP32 (senha com no mínimo 8 caracteres); a ESP32-CAM entra nela.
const char* SSID  = "CarroESP32";
const char* SENHA = "12345678";
#define CAM_IP "192.168.4.200"  // IP fixo configurado em CameraESP32.ino

// Pinos do L298N (mantenha os jumpers de ENA/ENB: motores sempre na velocidade máxima)
const int IN1 = 27, IN2 = 26;  // esteira esquerda
const int IN3 = 25, IN4 = 33;  // esteira direita

// Microservo do suporte da câmera (giro horizontal). Calibre os limites se o suporte bater.
const int SERVO_PINO = 18;
const int SERVO_MIN = 0, SERVO_MAX = 180, SERVO_CENTRO = 90;

const unsigned long TIMEOUT_MS = 500;  // para o carro se o celular parar de mandar comandos

WebServer server(80);
Servo servo;
unsigned long ultimoCmd = 0;
// shortcut: uma foto VGA de até 128 KiB em RAM; usar streaming se aumentar a resolução.
const size_t MAX_FOTO = 128 * 1024;
std::unique_ptr<uint8_t[]> ultimaFoto;
size_t tamanhoFoto = 0;
unsigned long capturaId = 0;

const char PAGINA[] = R"html(<!doctype html><html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Controle · VETRA</title><style>
:root{color-scheme:light;--bg:#f3f4ee;--card:#fffefa;--ink:#203e35;--muted:#61756c;--line:#dce3d9;--green:#17634e}*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:15px system-ui,-apple-system,sans-serif}button,input{font:inherit}button,a,input{outline-offset:5px}button{cursor:pointer;touch-action:manipulation}button:focus-visible,a:focus-visible,input:focus-visible{outline:3px solid #bd821c}a{color:var(--green)}.wrap{max-width:1080px;margin:auto;padding:30px 24px}.top{display:flex;align-items:center;justify-content:space-between;gap:16px;border-bottom:1px solid var(--line);padding-bottom:22px}.brand{font-size:23px;font-weight:800;letter-spacing:3px}.brand small{display:block;font-size:10px;letter-spacing:2px;color:var(--muted);margin-top:4px}.tag{border:1px solid var(--line);border-radius:24px;padding:8px 12px;font-size:12px}.intro{margin:32px 0 24px}.eyebrow{font-size:11px;letter-spacing:2px;text-transform:uppercase;color:var(--green);font-weight:700}h1{font-size:clamp(28px,5vw,40px);letter-spacing:-1.5px;margin:8px 0}h2{font-size:18px;margin:0}p{line-height:1.6}.muted{color:var(--muted)}.intro p{margin:0}.layout{display:grid;grid-template-columns:360px 1fr;gap:22px;align-items:start}.card{background:var(--card);border:1px solid var(--line);border-radius:20px;overflow:hidden}.head{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:22px;border-bottom:1px solid var(--line)}.number{font-size:11px;color:var(--muted);letter-spacing:1px}.body{padding:22px}.hint{font-size:12px;color:var(--muted);line-height:1.7}.drive-status{display:flex;align-items:center;gap:8px;font-size:13px}.dot{height:7px;width:7px;border-radius:50%;background:var(--green)}#cruz{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;max-width:290px;margin:24px auto}.direction{height:76px;border:1px solid var(--line);border-radius:16px;background:#f0f3eb;color:var(--ink);font-size:26px;display:grid;place-content:center;gap:3px}.direction small{font-size:10px;font-weight:600}.direction:hover{background:#e3eadc}.direction.on{background:var(--green);border-color:var(--green);color:white;box-shadow:0 4px 12px #17634e30}.direction.stop{background:#fbece6;color:#9a3928;border-color:#f0d1c6}.servo{border-top:1px solid var(--line);padding-top:22px}.servo label{font-size:13px;font-weight:650}.servo input{display:block;width:100%;margin:22px 0 12px;accent-color:var(--green);min-height:30px}.scale{display:flex;justify-content:space-between;font-size:11px;color:var(--muted)}.preview{aspect-ratio:4/3;position:relative;background:#e8ede3;display:grid;place-items:center;overflow:hidden}.preview img{width:100%;height:100%;object-fit:contain;position:absolute;inset:0}.empty{text-align:center;color:var(--muted);padding:25px}.empty svg{display:block;width:46px;height:46px;margin:0 auto 16px;color:#6c8975}.empty b{display:block;font-size:16px;color:var(--ink);margin-bottom:6px}.empty span{font-size:12px}.capture-footer{padding:20px 22px}.primary{display:flex;align-items:center;justify-content:center;gap:10px;min-height:50px;padding:12px 22px;background:var(--green);color:white;border:0;border-radius:12px;font-weight:650;width:100%}.primary:hover{background:#104d3c}.primary svg{width:20px;height:20px}.feedback{min-height:20px;font-size:12px;color:var(--muted);margin:12px 0 0}.foot{display:flex;justify-content:space-between;gap:16px;font-size:11px;color:var(--muted);margin-top:24px;padding-top:18px;border-top:1px solid var(--line)}.camera-only{max-width:760px}.camera-only .intro{margin-top:28px}[hidden]{display:none!important}@media(max-width:760px){.wrap{padding:20px 16px}.layout{grid-template-columns:1fr}.intro{margin-top:26px}.head,.body{padding:18px}.direction{height:70px}#cruz{margin:20px auto}.foot{flex-wrap:wrap}.tag{font-size:10px}h1{letter-spacing:-1px}} 
.settings{display:grid;gap:12px;margin-bottom:18px}.settings label{display:grid;gap:6px;font-size:12px;font-weight:650}.settings input,.settings select{width:100%;min-height:44px;border:1px solid var(--line);border-radius:10px;padding:10px;background:var(--card);color:var(--ink);font:inherit}.result{border-top:1px solid var(--line);margin-top:18px;padding-top:16px}.result h3{font-size:15px;margin:0 0 8px}.result p{font-size:13px;margin:8px 0}.result ul{font-size:12px;padding-left:18px;line-height:1.6}button:disabled,input:disabled{opacity:.55;cursor:wait}
</style></head><body>
<main class="wrap"><header class="top"><div class="brand">VETRA<small>EXPLORAR · OBSERVAR · CUIDAR</small></div><span class="tag">Controle do robô</span></header>
<div class="intro"><span class="eyebrow">Tudo ao seu alcance</span><h1>Explore com outro olhar.</h1><p class="muted">Conduza o robô, ajuste o enquadramento e capture.</p></div>
<div class="layout"><section class="card" aria-labelledby="drive-title"><div class="head"><h2 id="drive-title">Movimento</h2><span class="number">01 / CONTROLE</span></div><div class="body">
<div class="drive-status"><span class="dot" aria-hidden="true"></span><span id="movimento" role="status">Comando: parado</span></div>
<div id="cruz" role="group" aria-label="Direção do robô">
<span></span><button class="direction" data-d="F" aria-label="Mover para frente" aria-pressed="false">↑<small>Frente</small></button><span></span>
<button class="direction" data-d="L" aria-label="Girar à esquerda" aria-pressed="false">←<small>Esquerda</small></button><button class="direction stop" data-d="S" aria-label="Parar o robô">■<small>Parar</small></button><button class="direction" data-d="R" aria-label="Girar à direita" aria-pressed="false">→<small>Direita</small></button>
<span></span><button class="direction" data-d="B" aria-label="Mover para trás" aria-pressed="false">↓<small>Ré</small></button><span></span></div>
<p class="hint">Toque para mover. Toque de novo na mesma direção ou em Parar para interromper.</p>
<div class="servo"><label for="servo">Enquadramento da câmera</label><input id="servo" type="range" min="0" max="180" value="90"><div class="scale"><span>0° · Esquerda</span><output id="angulo" for="servo">90°</output><span>Direita · 180°</span></div></div>
</div></section><section class="card" aria-labelledby="capture-title">
<div class="head"><h2 id="capture-title">Visão da câmera</h2><span class="number">640 × 480</span></div>
<div class="preview"><div class="empty" id="placeholder"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.5" aria-hidden="true"><path d="M8 5 9.5 3h5L16 5h4a1 1 0 0 1 1 1v13a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V6a1 1 0 0 1 1-1Z"/><circle cx="12" cy="12" r="4"/></svg><b>Um novo ponto de vista.</b><span>Toque em capturar para ver a imagem.</span></div><img id="foto" alt="Última imagem capturada pela câmera do robô" hidden></div>
<div class="capture-footer"><div class="settings"><label for="servidor">IP do Python (opcional para analisar)<input id="servidor" type="text" inputmode="decimal" placeholder="Ex.: 192.168.4.2" autocomplete="off" spellcheck="false"></label><label for="cultura">Cultura<select id="cultura"><option>Tomate</option><option>Pimentão</option><option>Morango</option><option>Batata</option><option>Laranja</option></select></label></div><button class="primary" id="capturar"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.5" aria-hidden="true"><path d="M8 5 9.5 3h5L16 5h4a1 1 0 0 1 1 1v13a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V6a1 1 0 0 1 1-1Z"/><circle cx="12" cy="12" r="4"/></svg>Capturar imagem</button><p id="erro" class="feedback" role="status" aria-live="polite">Capture uma foto. Informe o IP do Python para ativar a análise YOLO.</p><section class="result" id="resultado" aria-labelledby="result-title" hidden><h3 id="result-title">Análise da imagem</h3><p id="diagnostico"></p><p class="muted" id="classe"></p><p id="proximo"></p><ul id="avisos"></ul></section></div>
</section></div>
<footer class="foot"><span>VETRA · Inspeção visual</span><span>Rede local · CarroESP32</span></footer></main>
<script>
let atual = 'S', analisando = false;
const botoes = document.querySelectorAll('button[data-d]');
const nomes = {F: 'frente', B: 'ré', L: 'esquerda', R: 'direita', S: 'parado'};
const send = () => { if (!analisando) fetch(`/cmd?d=${atual}`).catch(() => {}); };
botoes.forEach(b => b.onclick = () => {
  atual = atual == b.dataset.d ? 'S' : b.dataset.d;
  botoes.forEach(x => {
    const ativo = x.dataset.d == atual && atual != 'S';
    x.classList.toggle('on', ativo);
    if (x.dataset.d != 'S') x.setAttribute('aria-pressed', String(ativo));
  });
  document.getElementById('movimento').textContent = 'Comando: ' + nomes[atual];
  send();
});
// Reenvia o comando; o firmware para os motores após 500 ms sem recebê-lo.
setInterval(send, 200);
document.getElementById('servo').oninput = e => {
  document.getElementById('angulo').textContent = e.target.value + '°';
  fetch(`/servo?a=${e.target.value}`).catch(() => {});
};
const foto = document.getElementById('foto'), erro = document.getElementById('erro');
const placeholder = document.getElementById('placeholder');
const capturar = document.getElementById('capturar'), resultado = document.getElementById('resultado');
const servidor = document.getElementById('servidor'), cultura = document.getElementById('cultura');
let fotoURL;
foto.onload = () => { foto.hidden = false; placeholder.hidden = true; };
foto.onerror = () => { erro.textContent = 'Não foi possível exibir a foto capturada.'; };
capturar.onclick = async () => {
  const ip = servidor.value.trim();
  atual = 'S';
  send();
  analisando = true;
  botoes.forEach(b => {
    b.classList.toggle('on', false);
    if (b.dataset.d != 'S') b.setAttribute('aria-pressed', 'false');
    b.disabled = true;
  });
  const servo = document.getElementById('servo');
  servo.disabled = capturar.disabled = true;
  document.getElementById('movimento').textContent = 'Comando: parado';
  resultado.hidden = true;
  foto.hidden = true;
  placeholder.hidden = false;
  erro.textContent = 'Capturando imagem…';
  let etapa = 'captura';
  try {
    const captura = await fetch('/capture', {cache: 'no-store', signal: AbortSignal.timeout(15000)});
    if (!captura.ok) throw new Error(await captura.text());
    const imagem = await captura.blob();
    if (fotoURL) URL.revokeObjectURL(fotoURL);
    fotoURL = URL.createObjectURL(imagem);
    foto.src = fotoURL;
    if (!/^192\.168\.4\.\d{1,3}$/.test(ip) || +ip.split('.')[3] < 2 || +ip.split('.')[3] > 254 || ip == '192.168.4.200') {
      erro.textContent = 'Foto capturada. Informe o IP do Python (192.168.4.x) para analisar a próxima captura.';
      return;
    }
    etapa = 'análise';
    erro.textContent = 'Foto capturada. Analisando com YOLO…';
    const resposta = await fetch('/analyze', {
      method: 'POST',
      body: new URLSearchParams({ip, crop: cultura.value, captura: captura.headers.get('X-Capture-Id')}),
      signal: AbortSignal.timeout(45000),
    });
    if (!resposta.ok) throw new Error(await resposta.text());
    const dados = await resposta.json();
    if (dados.simulated !== false || typeof dados.problem !== 'string' || !Number.isFinite(dados.confidence) || !dados.interpretation) {
      throw new Error('Resposta inesperada do servidor Python.');
    }
    document.getElementById('diagnostico').textContent = dados.problem;
    document.getElementById('classe').textContent = 'Classe: ' + dados.predicted_class + ' · Escore do modelo: ' + (dados.confidence * 100).toFixed(1) + '%' + (dados.inconclusive ? ' · Inconclusivo' : '');
    document.getElementById('proximo').textContent = dados.interpretation.next_step;
    const avisos = document.getElementById('avisos');
    avisos.replaceChildren();
    for (const aviso of dados.interpretation.warnings) {
      const item = document.createElement('li');
      item.textContent = aviso;
      avisos.appendChild(item);
    }
    resultado.hidden = false;
    erro.textContent = 'Análise concluída para a foto exibida.';
  } catch (e) {
    erro.textContent = 'Falha na ' + etapa + ': ' + e.message;
  } finally {
    analisando = false;
    capturar.disabled = servo.disabled = false;
    botoes.forEach(b => { b.disabled = false; });
  }
};
</script></body></html>)html";

// esq/dir: 1 = frente, -1 = ré, 0 = parado. Esteira girando ao contrário: troque os fios do motor.
void mover(int esq, int dir) {
  digitalWrite(IN1, esq > 0);
  digitalWrite(IN2, esq < 0);
  digitalWrite(IN3, dir > 0);
  digitalWrite(IN4, dir < 0);
}

void handleCmd() {
  switch (server.arg("d").charAt(0)) {
    case 'F': mover(1, 1);   break;
    case 'B': mover(-1, -1); break;
    case 'L': mover(-1, 1);  break;  // tanque: gira no próprio eixo
    case 'R': mover(1, -1);  break;
    default:  mover(0, 0);
  }
  ultimoCmd = millis();
  server.send(204);
}

void handleServo() {
  if (!server.hasArg("a")) {
    server.send(400, "text/plain", "Use /servo?a=<graus>");
    return;
  }
  servo.write(constrain(server.arg("a").toInt(), SERVO_MIN, SERVO_MAX));
  server.send(204);
}

void handleCapture() {
  // HTTP síncrono: os motores devem estar parados antes de qualquer espera de rede.
  mover(0, 0);
  ultimoCmd = 0;
  ultimaFoto.reset();
  tamanhoFoto = 0;
  WiFiClient client;
  HTTPClient http;
  http.setConnectTimeout(3000);
  http.setTimeout(10000);
  http.begin(client, "http://" CAM_IP "/capture");
  int status = http.GET();
  int tamanho = http.getSize();
  if (status != 200 || tamanho <= 0 || tamanho > static_cast<int>(MAX_FOTO)) {
    http.end();
    server.send(502, "text/plain; charset=utf-8", "Câmera indisponível ou JPEG fora do limite de 128 KiB.");
    return;
  }
  if (ESP.getFreeHeap() < static_cast<size_t>(tamanho) + 64 * 1024) {
    http.end();
    server.send(503, "text/plain; charset=utf-8", "Memória insuficiente para capturar. Tente novamente.");
    return;
  }
  ultimaFoto.reset(new (std::nothrow) uint8_t[tamanho]);
  if (!ultimaFoto) {
    http.end();
    server.send(503, "text/plain; charset=utf-8", "Sem memória para a foto.");
    return;
  }
  http.getStreamPtr()->setTimeout(10000);
  size_t lidos = http.getStreamPtr()->readBytes(ultimaFoto.get(), tamanho);
  http.end();
  if (lidos != static_cast<size_t>(tamanho)) {
    ultimaFoto.reset();
    server.send(502, "text/plain; charset=utf-8", "A câmera enviou uma foto incompleta.");
    return;
  }
  tamanhoFoto = lidos;
  ++capturaId;
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-Capture-Id", String(capturaId));
  server.setContentLength(tamanhoFoto);
  server.send(200, "image/jpeg", "");
  server.sendContent(reinterpret_cast<const char*>(ultimaFoto.get()), tamanhoFoto);
}

void handleAnalyze() {
  mover(0, 0);
  ultimoCmd = 0;
  IPAddress ip;
  if (!ip.fromString(server.arg("ip")) || ip[0] != 192 || ip[1] != 168 || ip[2] != 4 ||
      ip[3] < 2 || ip[3] > 254 || ip[3] == 200) {
    server.send(400, "text/plain; charset=utf-8", "Use o IP do computador na rede CarroESP32.");
    return;
  }
  String crop = server.arg("crop");
  if (crop != "Tomate" && crop != "Pimentão" && crop != "Morango" && crop != "Batata" && crop != "Laranja") {
    server.send(400, "text/plain; charset=utf-8", "Cultura não suportada.");
    return;
  }
  if (!tamanhoFoto || server.arg("captura") != String(capturaId)) {
    server.send(409, "text/plain; charset=utf-8", "A foto expirou. Capture novamente.");
    return;
  }
  // A cultura é validada acima; apenas Pimentão exige escape UTF-8 na URL.
  crop.replace("ã", "%C3%A3");
  WiFiClient client;
  HTTPClient http;
  http.setConnectTimeout(3000);
  http.setTimeout(30000);
  http.begin(client, "http://" + ip.toString() + ":8010/api/classification/predict?crop=" + crop);
  http.addHeader("Content-Type", "image/jpeg");
  int status = http.POST(ultimaFoto.get(), tamanhoFoto);
  if (status != 200) {
    http.end();
    server.send(502, "text/plain; charset=utf-8", "YOLO indisponível. Confira o IP e inicie o Python em 0.0.0.0:8010. HTTP: " + String(status));
    return;
  }
  String resposta = http.getString();
  http.end();
  server.send(200, "application/json", resposta);
}

void setup() {
  Serial.begin(115200);
  for (int p : {IN1, IN2, IN3, IN4}) pinMode(p, OUTPUT);
  mover(0, 0);

  servo.setPeriodHertz(50);
  servo.attach(SERVO_PINO, 500, 2400);
  servo.write(SERVO_CENTRO);

  WiFi.softAP(SSID, SENHA);
  Serial.print("Conecte em ");
  Serial.print(SSID);
  Serial.print(" e abra http://");
  Serial.println(WiFi.softAPIP());  // 192.168.4.1

  server.on("/", [] { server.send(200, "text/html", PAGINA); });
  server.on("/cmd", handleCmd);
  server.on("/servo", handleServo);
  server.on("/capture", HTTP_GET, handleCapture);
  server.on("/analyze", HTTP_POST, handleAnalyze);
  server.begin();
}

void loop() {
  server.handleClient();
  if (ultimoCmd && millis() - ultimoCmd > TIMEOUT_MS) {
    mover(0, 0);
    ultimoCmd = 0;
  }
}
