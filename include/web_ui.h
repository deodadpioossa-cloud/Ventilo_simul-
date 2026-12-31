#pragma once

#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="fr">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no" />
  <title>Ventilateur Connecté</title>
  <style>
    :root {
      --bg-top: #f4f9fb;
      --bg-bottom: #e8f1f5;
      --surface: #ffffff;
      --border-soft: #dce8ee;
      --text-main: #15202b;
      --text-muted: #5a6b7c;
      --teal: #0d7488;
      --red: #e04f47;
      --red-text: #c23931;
      --cyan: #0ea5c6;
      --blue: #2f6fed;
      --idle-bg: #f1f6f8;
      --idle-border: #dce7ec;
      --idle-text: #354959;
    }

    * {
      box-sizing: border-box;
      -webkit-tap-highlight-color: transparent;
      user-select: none;
    }

    html, body {
      margin: 0;
      padding: 0;
      min-height: 100%;
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
      color: var(--text-main);
      background:
        radial-gradient(circle at 50% 34%, rgba(29, 180, 211, 0.1) 0%, rgba(29, 180, 211, 0) 58%),
        linear-gradient(180deg, var(--bg-top) 0%, var(--bg-bottom) 100%);
    }

    body {
      display: flex;
      justify-content: center;
      align-items: stretch;
    }

    .app {
      width: 100%;
      max-width: 410px;
      min-height: 100dvh;
      padding: 28px 20px 24px;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: space-between;
      gap: 20px;
    }

    .header {
      width: 100%;
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 6px;
    }

    .title {
      margin: 0;
      font-size: 20px;
      font-weight: 700;
      letter-spacing: 0.06em;
      text-transform: uppercase;
      color: #141e27;
      text-align: center;
    }

    .subtitle {
      margin: 0;
      font-size: 12.5px;
      font-weight: 500;
      color: var(--text-muted);
      letter-spacing: 0.02em;
    }

    .center-stage {
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 24px;
      margin: auto 0;
    }

    .status-pill {
      display: inline-flex;
      align-items: center;
      gap: 9px;
      padding: 9px 18px;
      border-radius: 999px;
      background: rgba(255, 255, 255, 0.92);
      border: 1px solid var(--border-soft);
      box-shadow: 0 6px 18px rgba(17, 56, 74, 0.06);
      font-size: 15px;
      font-weight: 600;
      color: #1b242e;
      transition: border-color 0.25s ease, box-shadow 0.25s ease;
    }

    .status-dot {
      width: 9px;
      height: 9px;
      border-radius: 50%;
      background: var(--red);
      box-shadow: 0 0 0 3px rgba(224, 79, 71, 0.18);
      transition: background-color 0.25s ease, box-shadow 0.25s ease;
      flex-shrink: 0;
    }

    .status-pill.speed-1 .status-dot {
      background: var(--teal);
      box-shadow: 0 0 0 4px rgba(13, 116, 136, 0.18);
    }

    .status-pill.speed-2 .status-dot {
      background: var(--cyan);
      box-shadow: 0 0 0 4px rgba(14, 165, 198, 0.22);
    }

    .status-pill.speed-3 .status-dot {
      background: var(--blue);
      box-shadow: 0 0 0 4px rgba(47, 111, 237, 0.22);
    }

    .status-value {
      color: var(--teal);
      transition: color 0.25s ease;
    }

    .status-value.stopped {
      color: var(--red-text);
    }

    .status-value.fast {
      color: var(--blue);
    }

    .fan-outer-ring {
      width: 272px;
      height: 272px;
      border-radius: 50%;
      background: linear-gradient(145deg, rgba(255, 255, 255, 0.96), rgba(238, 246, 250, 0.9));
      border: 2px solid #dbeaf0;
      box-shadow:
        0 18px 40px rgba(17, 62, 82, 0.1),
        inset 0 2px 6px rgba(255, 255, 255, 0.95);
      display: flex;
      align-items: center;
      justify-content: center;
      position: relative;
      transition: box-shadow 0.35s ease, border-color 0.35s ease;
    }

    .fan-outer-ring.speed-1 {
      border-color: rgba(13, 116, 136, 0.35);
      box-shadow:
        0 18px 42px rgba(13, 116, 136, 0.14),
        inset 0 2px 6px rgba(255, 255, 255, 0.95);
    }

    .fan-outer-ring.speed-2 {
      border-color: rgba(14, 165, 198, 0.5);
      box-shadow:
        0 18px 44px rgba(14, 165, 198, 0.2),
        inset 0 2px 6px rgba(255, 255, 255, 0.95);
    }

    .fan-outer-ring.speed-3 {
      border-color: rgba(47, 111, 237, 0.52);
      box-shadow:
        0 20px 48px rgba(47, 111, 237, 0.24),
        inset 0 2px 6px rgba(255, 255, 255, 0.95);
    }

    .fan-inner-disc {
      width: 234px;
      height: 234px;
      border-radius: 50%;
      background: radial-gradient(circle at 35% 30%, #ffffff 0%, #e7f3f8 62%, #d3e7f0 100%);
      border: 1px solid #d1e4ec;
      box-shadow: inset 0 6px 18px rgba(18, 60, 80, 0.08);
      display: flex;
      align-items: center;
      justify-content: center;
      position: relative;
      overflow: hidden;
    }

    .airflow-ring {
      position: absolute;
      inset: 10px;
      border-radius: 50%;
      border: 2px dashed rgba(14, 165, 198, 0);
      transition: border-color 0.35s ease, opacity 0.35s ease;
      pointer-events: none;
    }

    .fan-outer-ring.speed-1 .airflow-ring {
      border-color: rgba(13, 116, 136, 0.2);
    }

    .fan-outer-ring.speed-2 .airflow-ring {
      border-color: rgba(14, 165, 198, 0.36);
    }

    .fan-outer-ring.speed-3 .airflow-ring {
      border-color: rgba(47, 111, 237, 0.44);
    }

    .fan-svg {
      width: 194px;
      height: 194px;
      display: block;
      will-change: transform;
      filter: drop-shadow(0 6px 10px rgba(16, 54, 72, 0.14));
    }

    .bottom-area {
      width: 100%;
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 14px;
    }

    .dock {
      width: 100%;
      background: rgba(255, 255, 255, 0.96);
      border: 1px solid var(--border-soft);
      border-radius: 28px;
      padding: 18px 14px 16px;
      box-shadow: 0 12px 30px rgba(18, 52, 68, 0.08);
      display: grid;
      grid-template-columns: repeat(4, 1fr);
      gap: 8px;
    }

    .speed-btn {
      background: none;
      border: none;
      padding: 2px 0;
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 9px;
      cursor: pointer;
      outline: none;
    }

    .speed-btn:focus-visible .speed-circle {
      outline: 2px solid var(--teal);
      outline-offset: 3px;
    }

    .speed-circle {
      width: 56px;
      height: 56px;
      border-radius: 50%;
      display: flex;
      align-items: center;
      justify-content: center;
      font-size: 20px;
      font-weight: 600;
      background: var(--idle-bg);
      color: var(--idle-text);
      border: 1px solid var(--idle-border);
      transition: transform 0.18s ease, box-shadow 0.22s ease, background-color 0.22s ease, border-color 0.22s ease, color 0.22s ease;
    }

    .speed-btn:active .speed-circle {
      transform: scale(0.94);
    }

    .speed-label {
      font-size: 11px;
      font-weight: 700;
      letter-spacing: 0.05em;
      text-transform: uppercase;
      color: var(--text-muted);
      transition: color 0.2s ease;
    }

    .btn-0 .speed-circle {
      background: #fdf2f1;
      color: var(--red-text);
      border-color: rgba(224, 79, 71, 0.28);
    }
    .btn-0 .speed-label {
      color: var(--red-text);
    }
    .btn-0.active .speed-circle {
      background: var(--red);
      color: #ffffff;
      border-color: var(--red);
      box-shadow: 0 6px 16px rgba(224, 79, 71, 0.28), 0 0 0 5px rgba(224, 79, 71, 0.18);
      transform: translateY(-2px);
    }

    .btn-1.active .speed-circle {
      background: var(--teal);
      color: #ffffff;
      border-color: var(--teal);
      box-shadow: 0 6px 16px rgba(13, 116, 136, 0.26), 0 0 0 5px rgba(13, 116, 136, 0.18);
      transform: translateY(-2px);
    }
    .btn-1.active .speed-label {
      color: var(--teal);
    }

    .btn-2.active .speed-circle {
      background: var(--cyan);
      color: #ffffff;
      border-color: var(--cyan);
      box-shadow: 0 6px 16px rgba(14, 165, 198, 0.28), 0 0 0 5px rgba(14, 165, 198, 0.2);
      transform: translateY(-2px);
    }
    .btn-2.active .speed-label {
      color: #0b84a0;
    }

    .btn-3.active .speed-circle {
      background: var(--blue);
      color: #ffffff;
      border-color: var(--blue);
      box-shadow: 0 6px 16px rgba(47, 111, 237, 0.28), 0 0 0 5px rgba(47, 111, 237, 0.2);
      transform: translateY(-2px);
    }
    .btn-3.active .speed-label {
      color: var(--blue);
    }

    .footer {
      margin: 0;
      font-size: 12px;
      font-weight: 500;
      color: var(--text-muted);
      text-align: center;
    }
  </style>
</head>
<body>
  <main class="app">
    <header class="header">
      <h1 class="title">Ventilateur Connecté</h1>
      <p class="subtitle">Pilotage 3 vitesses</p>
    </header>

    <section class="center-stage" aria-live="polite">
      <div id="statusPill" class="status-pill speed-0">
        <span class="status-dot" aria-hidden="true"></span>
        <span>
          Statut : <span id="statusPrefix"></span>
          <span id="statusValue" class="status-value stopped">Arrêté</span>
        </span>
      </div>

      <div id="fanRing" class="fan-outer-ring speed-0">
        <div class="fan-inner-disc">
          <div id="airflowRing" class="airflow-ring"></div>
          <svg id="fanRotor" class="fan-svg" viewBox="0 0 200 200" aria-label="Animation du ventilateur">
            <defs>
              <linearGradient id="bladeGrad" x1="0%" y1="0%" x2="100%" y2="100%">
                <stop offset="0%" stop-color="#38bdf8" />
                <stop offset="55%" stop-color="#1496b5" />
                <stop offset="100%" stop-color="#0b5c70" />
              </linearGradient>
              <radialGradient id="hubGrad" cx="38%" cy="32%" r="65%">
                <stop offset="0%" stop-color="#ffffff" />
                <stop offset="65%" stop-color="#cbd8e0" />
                <stop offset="100%" stop-color="#8da1ae" />
              </radialGradient>
            </defs>

            <g id="blades" fill="url(#bladeGrad)">
              <path d="M100,100 C92,70 68,40 85,22 C102,6 128,24 123,55 C120,74 111,88 100,100 Z" />
              <path d="M100,100 C92,70 68,40 85,22 C102,6 128,24 123,55 C120,74 111,88 100,100 Z" transform="rotate(72 100 100)" />
              <path d="M100,100 C92,70 68,40 85,22 C102,6 128,24 123,55 C120,74 111,88 100,100 Z" transform="rotate(144 100 100)" />
              <path d="M100,100 C92,70 68,40 85,22 C102,6 128,24 123,55 C120,74 111,88 100,100 Z" transform="rotate(216 100 100)" />
              <path d="M100,100 C92,70 68,40 85,22 C102,6 128,24 123,55 C120,74 111,88 100,100 Z" transform="rotate(288 100 100)" />
            </g>

            <circle cx="100" cy="100" r="24" fill="url(#hubGrad)" stroke="#7c93a1" stroke-width="2" />
            <circle cx="100" cy="100" r="9" fill="#0d7488" opacity="0.85" />
          </svg>
        </div>
      </div>
    </section>

    <footer class="bottom-area">
      <div class="dock" role="group" aria-label="Sélection de vitesse">
        <button class="speed-btn btn-0 active" data-speed="0" type="button">
          <span class="speed-circle">0</span>
          <span class="speed-label">Arrêt</span>
        </button>
        <button class="speed-btn btn-1" data-speed="1" type="button">
          <span class="speed-circle">1</span>
          <span class="speed-label">Lent</span>
        </button>
        <button class="speed-btn btn-2" data-speed="2" type="button">
          <span class="speed-circle">2</span>
          <span class="speed-label">Moyen</span>
        </button>
        <button class="speed-btn btn-3" data-speed="3" type="button">
          <span class="speed-circle">3</span>
          <span class="speed-label">Rapide</span>
        </button>
      </div>

      <p class="footer">Connecté en direct à l'ESP8266 (sans Internet) • Relais</p>
    </footer>
  </main>

  <script>
    (function () {
      const TARGET_DEG_PER_SEC = {
        0: 0,
        1: 160,
        2: 420,
        3: 820
      };

      const STATUS_LABELS = {
        0: { prefix: "", value: "Arrêté", cls: "status-value stopped" },
        1: { prefix: "En marche -", value: "Vitesse 1", cls: "status-value" },
        2: { prefix: "En marche -", value: "Vitesse 2", cls: "status-value" },
        3: { prefix: "En marche -", value: "Vitesse 3", cls: "status-value fast" }
      };

      const fanRotor = document.getElementById("fanRotor");
      const airflowRing = document.getElementById("airflowRing");
      const fanRing = document.getElementById("fanRing");
      const statusPill = document.getElementById("statusPill");
      const statusPrefix = document.getElementById("statusPrefix");
      const statusValue = document.getElementById("statusValue");
      const buttons = Array.from(document.querySelectorAll(".speed-btn"));

      let currentSpeed = 0;
      let targetVelocity = TARGET_DEG_PER_SEC[currentSpeed];
      let velocity = targetVelocity;
      let rotorAngle = 0;
      let ringAngle = 0;
      let lastTime = performance.now();

      function updateUI(speed) {
        currentSpeed = speed;
        targetVelocity = TARGET_DEG_PER_SEC[speed] ?? 0;

        buttons.forEach((btn) => {
          btn.classList.toggle("active", Number(btn.dataset.speed) === speed);
        });

        fanRing.className = "fan-outer-ring speed-" + speed;
        statusPill.className = "status-pill speed-" + speed;

        const info = STATUS_LABELS[speed] || STATUS_LABELS[0];
        statusPrefix.textContent = info.prefix;
        statusValue.textContent = info.value;
        statusValue.className = info.cls;
      }

      async function setSpeed(speed) {
        updateUI(speed);

        try {
          const res = await fetch("/api/speed?v=" + speed, { method: "POST" });
          if (res.ok) {
            const data = await res.json();
            if (typeof data.speed === "number") {
              updateUI(data.speed);
            }
          }
        } catch (_) {
        }
      }

      async function syncStatus() {
        try {
          const res = await fetch("/api/status");
          if (res.ok) {
            const data = await res.json();
            if (typeof data.speed === "number") {
              updateUI(data.speed);
            }
          }
        } catch (_) {
        }
      }

      buttons.forEach((btn) => {
        btn.addEventListener("click", () => {
          setSpeed(Number(btn.dataset.speed));
        });
      });

      syncStatus();

      function animate(now) {
        const dt = Math.min((now - lastTime) / 1000, 0.05);
        lastTime = now;

        const accelFactor = targetVelocity === 0 ? 2.4 : 4.2;
        velocity += (targetVelocity - velocity) * Math.min(1, dt * accelFactor);
        if (targetVelocity === 0 && Math.abs(velocity) < 1.5) {
          velocity = 0;
        }

        if (velocity > 0) {
          rotorAngle = (rotorAngle + velocity * dt) % 360;
          ringAngle = (ringAngle - velocity * 0.35 * dt) % 360;
          fanRotor.style.transform = "rotate(" + rotorAngle.toFixed(2) + "deg)";
          airflowRing.style.transform = "rotate(" + ringAngle.toFixed(2) + "deg)";
        }

        requestAnimationFrame(animate);
      }

      requestAnimationFrame(animate);
    })();
  </script>
</body>
</html>)rawliteral";
