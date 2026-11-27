#ifndef INDEX_HTML_H
#define INDEX_HTML_H

#include <Arduino.h>

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 Radar - Velocidade</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; }
    body { background-color: #0f172a; color: #f8fafc; display: flex; flex-direction: column; align-items: center; justify-content: center; min-height: 100vh; padding: 20px; }
    .card { background: #1e293b; padding: 30px; border-radius: 20px; box-shadow: 0 10px 25px rgba(0,0,0,0.5); text-align: center; width: 100%; max-width: 400px; border: 1px solid #334155; }
    h1 { font-size: 1.2rem; color: #94a3b8; text-transform: uppercase; letter-spacing: 2px; margin-bottom: 20px; }
    .speed-display { font-size: 4.5rem; font-weight: 800; color: #38bdf8; margin: 10px 0; line-height: 1; }
    .unit { font-size: 1.5rem; color: #64748b; font-weight: 400; }
    .badge { display: inline-block; padding: 8px 16px; border-radius: 50px; font-weight: 600; font-size: 0.9rem; margin-top: 15px; text-transform: uppercase; }
    .status-normal { background-color: #064e3b; color: #34d399; }
    .status-over { background-color: #881337; color: #fb7185; animation: blink 0.8s infinite; }
    .status-idle { background-color: #334155; color: #94a3b8; }
    @keyframes blink { 50% { opacity: 0.5; } }
    .footer { margin-top: 25px; font-size: 0.8rem; color: #64748b; }
  </style>
</head>
<body>
  <div class="card">
    <h1>Radar de Velocidade</h1>
    <div class="speed-display"><span id="speedValue">0.0</span> <span class="unit">cm/s</span></div>
    <div id="statusBadge" class="badge status-idle">Aguardando veículo...</div>
    <div class="footer">ESP32 Web Server • Telemetria Ativa</div>
  </div>
  <script>
    setInterval(() => {
      fetch('/data')
        .then(response => response.json())
        .then(data => {
          document.getElementById('speedValue').innerText = data.speed.toFixed(1);
          const badge = document.getElementById('statusBadge');
          if (data.status === "OVER") { 
            badge.innerText = "Excesso!"; 
            badge.className = "badge status-over"; 
          } else if (data.status === "NORMAL" || data.status === "OK") { 
            badge.innerText = "Normal"; 
            badge.className = "badge status-normal"; 
          } else { 
            badge.innerText = "Aguardando..."; 
            badge.className = "badge status-idle"; 
          }
        }).catch(err => console.error(err));
    }, 300);
  </script>
</body>
</html>
)rawliteral";

#endif
