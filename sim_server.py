#!/usr/bin/env python3
"""Serveur de simulation local (stdlib uniquement) pour Ventiloconnecter.

Lit directement include/web_ui.h, reproduit l'API de src/main.cpp
(logique active-LOW + temps mort de 30 ms) et expose un tableau de bord /sim.
"""

from __future__ import annotations

import argparse
from collections import deque
from datetime import datetime
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import re
import socket
import threading
import time
from urllib.parse import parse_qs, urlparse

PROJECT_ROOT = Path(__file__).resolve().parent
WEB_UI_PATH = PROJECT_ROOT / "include" / "web_ui.h"
DEAD_TIME_SEC = 0.030  # 30 ms comme dans applySpeed()

RELAY_DEFS = (
    {"index": 1, "name": "V1", "gpio": 2, "color": "green"},
    {"index": 2, "name": "V2", "gpio": 14, "color": "yellow"},
    {"index": 3, "name": "V3", "gpio": 12, "color": "red"},
)

RAW_HTML_PATTERN = re.compile(
    r'const\s+char\s+INDEX_HTML\[\]\s+PROGMEM\s*=\s*R"rawliteral\((.*?)\)rawliteral"\s*;',
    re.DOTALL,
)


def load_index_html() -> str:
    """Relit include/web_ui.h a chaque requete pour refleter les modifications."""
    content = WEB_UI_PATH.read_text(encoding="utf-8")
    match = RAW_HTML_PATTERN.search(content)
    if not match:
        raise ValueError(f"INDEX_HTML introuvable dans {WEB_UI_PATH}")
    return match.group(1)


SIM_DASHBOARD_HTML = """<!DOCTYPE html>
<html lang="fr">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>Simulateur local — Ventiloconnecter</title>
  <style>
    :root {
      --bg: #eef4f7;
      --panel: #ffffff;
      --border: #d5e2e9;
      --text: #15202b;
      --muted: #5a6b7c;
      --green: #16a34a;
      --yellow: #ca8a04;
      --red: #dc2626;
      --slate: #94a3b8;
      --accent: #0d7488;
      --log-bg: #0f172a;
      --log-text: #e2e8f0;
    }

    * { box-sizing: border-box; }

    body {
      margin: 0;
      min-height: 100vh;
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
      color: var(--text);
      background: var(--bg);
      padding: 20px;
    }

    .layout {
      max-width: 1120px;
      margin: 0 auto;
      display: grid;
      grid-template-columns: 420px 1fr;
      gap: 20px;
      align-items: start;
    }

    .card {
      background: var(--panel);
      border: 1px solid var(--border);
      border-radius: 18px;
      box-shadow: 0 10px 28px rgba(17, 56, 74, 0.06);
      overflow: hidden;
    }

    .card-header {
      padding: 14px 18px;
      border-bottom: 1px solid var(--border);
      display: flex;
      justify-content: space-between;
      align-items: center;
      gap: 12px;
    }

    .card-title {
      margin: 0;
      font-size: 15px;
      font-weight: 700;
      letter-spacing: 0.02em;
    }

    .badge {
      font-size: 12px;
      font-weight: 600;
      color: var(--accent);
      background: rgba(13, 116, 136, 0.1);
      padding: 4px 10px;
      border-radius: 999px;
    }

    .phone-frame {
      padding: 12px;
      background: #dce7ec;
    }

    .phone-frame iframe {
      width: 100%;
      height: 700px;
      border: 0;
      border-radius: 14px;
      background: #f4f9fb;
      display: block;
    }

    .panel-body {
      padding: 18px;
      display: flex;
      flex-direction: column;
      gap: 18px;
    }

    .meta-row {
      display: flex;
      flex-wrap: wrap;
      gap: 10px;
      font-size: 13px;
      color: var(--muted);
    }

    .meta-chip {
      background: #f4f8fa;
      border: 1px solid var(--border);
      border-radius: 10px;
      padding: 6px 10px;
      color: var(--text);
      font-weight: 600;
    }

    .relays-grid {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 12px;
    }

    .relay-card {
      border: 1px solid var(--border);
      border-radius: 14px;
      padding: 14px;
      display: flex;
      flex-direction: column;
      gap: 10px;
      background: #f8fbfc;
      transition: border-color 0.2s ease, box-shadow 0.2s ease, background 0.2s ease;
    }

    .relay-card.active {
      background: #ffffff;
      border-color: var(--accent);
      box-shadow: 0 6px 16px rgba(13, 116, 136, 0.12);
    }

    .relay-head {
      display: flex;
      justify-content: space-between;
      align-items: center;
    }

    .relay-name {
      font-size: 16px;
      font-weight: 700;
    }

    .led {
      width: 18px;
      height: 18px;
      border-radius: 50%;
      background: #cbd5e1;
      border: 2px solid #94a3b8;
      transition: background 0.2s ease, box-shadow 0.2s ease, border-color 0.2s ease;
    }

    .led.on.green {
      background: #22c55e;
      border-color: #15803d;
      box-shadow: 0 0 12px rgba(34, 197, 94, 0.8);
    }

    .led.on.yellow {
      background: #eab308;
      border-color: #a16207;
      box-shadow: 0 0 12px rgba(234, 179, 8, 0.85);
    }

    .led.on.red {
      background: #ef4444;
      border-color: #b91c1c;
      box-shadow: 0 0 12px rgba(239, 68, 68, 0.85);
    }

    .relay-detail {
      font-size: 13px;
      color: var(--muted);
      line-height: 1.45;
    }

    .pin-state {
      display: inline-block;
      font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
      font-size: 12px;
      font-weight: 700;
      padding: 2px 7px;
      border-radius: 6px;
      background: #e2e8f0;
      color: #334155;
    }

    .pin-state.low {
      background: #dcfce7;
      color: #166534;
    }

    .controls {
      display: flex;
      align-items: center;
      flex-wrap: wrap;
      gap: 8px;
    }

    .ctrl-btn {
      border: 1px solid var(--border);
      background: #f4f8fa;
      color: var(--text);
      border-radius: 10px;
      padding: 8px 14px;
      font-size: 13px;
      font-weight: 600;
      cursor: pointer;
    }

    .ctrl-btn:hover {
      background: #e6f0f4;
    }

    .ctrl-btn.active {
      background: var(--accent);
      border-color: var(--accent);
      color: #ffffff;
    }

    .serial-box {
      background: var(--log-bg);
      color: var(--log-text);
      border-radius: 12px;
      padding: 12px 14px;
      font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
      font-size: 12.5px;
      line-height: 1.5;
      height: 280px;
      overflow-y: auto;
      white-space: pre-wrap;
    }

    .serial-line {
      margin: 0 0 4px 0;
    }

    .serial-time {
      color: #64748b;
      margin-right: 8px;
    }

    .serial-dead {
      color: #fbbf24;
    }

    .small-link {
      font-size: 12.5px;
      color: var(--accent);
      text-decoration: none;
      font-weight: 600;
    }

    .small-link:hover { text-decoration: underline; }

    @media (max-width: 900px) {
      .layout {
        grid-template-columns: 1fr;
      }
      .relays-grid {
        grid-template-columns: 1fr;
      }
    }
  </style>
</head>
<body>
  <div class="layout">
    <section class="card">
      <div class="card-header">
        <h2 class="card-title">Interface web (include/web_ui.h)</h2>
        <a class="small-link" href="/" target="_blank" rel="noopener">Ouvrir plein écran ↗</a>
      </div>
      <div class="phone-frame">
        <iframe id="uiFrame" src="/" title="Interface Ventilateur Connecté"></iframe>
      </div>
    </section>

    <section class="card">
      <div class="card-header">
        <h2 class="card-title">Banc virtuel — Relais active-LOW</h2>
        <span id="phaseBadge" class="badge">Repos</span>
      </div>
      <div class="panel-body">
        <div class="meta-row">
          <div class="meta-chip">Vitesse courante : <span id="currentSpeed">0</span></div>
          <div class="meta-chip">Temps mort : <span id="deadTimeMs">30</span> ms</div>
          <div class="meta-chip">Transitions : <span id="transitionCount">0</span></div>
          <div class="meta-chip">Pont Wokwi : <span id="wokwiStatus">Déconnecté</span></div>
        </div>

        <div class="relays-grid" id="relaysGrid"></div>

        <div>
          <div style="font-size:13px;font-weight:700;margin-bottom:8px;">Test rapide API /api/speed</div>
          <div class="controls">
            <button class="ctrl-btn" data-speed="0" type="button">0 — Arrêt</button>
            <button class="ctrl-btn" data-speed="1" type="button">1 — Lent (V1)</button>
            <button class="ctrl-btn" data-speed="2" type="button">2 — Moyen (V2)</button>
            <button class="ctrl-btn" data-speed="3" type="button">3 — Rapide (V3)</button>
            <button class="ctrl-btn" id="reloadUiBtn" type="button" style="margin-left:auto;">Recharger UI</button>
          </div>
        </div>

        <div>
          <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:8px;">
            <span style="font-size:13px;font-weight:700;">Moniteur Série simulé (115200 bauds)</span>
            <span style="font-size:12px;color:var(--muted);">Actualisation 250 ms</span>
          </div>
          <div id="serialBox" class="serial-box"></div>
        </div>
      </div>
    </section>
  </div>

  <script>
    const relaysGrid = document.getElementById("relaysGrid");
    const serialBox = document.getElementById("serialBox");
    const currentSpeedEl = document.getElementById("currentSpeed");
    const deadTimeMsEl = document.getElementById("deadTimeMs");
    const transitionCountEl = document.getElementById("transitionCount");
    const wokwiStatusEl = document.getElementById("wokwiStatus");
    const phaseBadge = document.getElementById("phaseBadge");
    const uiFrame = document.getElementById("uiFrame");
    const ctrlButtons = Array.from(document.querySelectorAll(".ctrl-btn[data-speed]"));

    let lastLogSeq = 0;

    function renderRelays(relays) {
      relaysGrid.innerHTML = relays.map((r) => {
        const isLow = r.level === "LOW";
        return `
          <div class="relay-card ${isLow ? "active" : ""}">
            <div class="relay-head">
              <span class="relay-name">Relais ${r.name}</span>
              <span class="led ${isLow ? "on " + r.color : ""}" title="LED ${r.name}"></span>
            </div>
            <div class="relay-detail">
              GPIO : <strong>${r.gpio}</strong><br />
              Niveau : <span class="pin-state ${isLow ? "low" : ""}">${r.level}</span><br />
              Contact NO : <strong>${isLow ? "FERMÉ (ON)" : "OUVERT (OFF)"}</strong>
            </div>
          </div>
        `;
      }).join("");
    }

    function appendLogs(logs) {
      let appended = false;
      for (const entry of logs) {
        if (entry.seq <= lastLogSeq) continue;
        lastLogSeq = entry.seq;
        const p = document.createElement("p");
        p.className = "serial-line" + (entry.kind === "deadtime" ? " serial-dead" : "");
        const ts = document.createElement("span");
        ts.className = "serial-time";
        ts.textContent = "[" + entry.time + "]";
        p.appendChild(ts);
        p.appendChild(document.createTextNode(entry.message));
        serialBox.appendChild(p);
        appended = true;
      }
      if (appended) {
        serialBox.scrollTop = serialBox.scrollHeight;
      }
    }

    async function refreshState() {
      try {
        const res = await fetch("/api/sim");
        if (!res.ok) return;
        const data = await res.json();
        currentSpeedEl.textContent = String(data.speed);
        deadTimeMsEl.textContent = String(data.dead_time_ms);
        transitionCountEl.textContent = String(data.transitions);
        if (data.wokwi_connected) {
          wokwiStatusEl.textContent = "Connecté (" + data.wokwi_target + ")";
          wokwiStatusEl.style.color = "#16a34a";
        } else {
          wokwiStatusEl.textContent = "Déconnecté (" + data.wokwi_target + ")";
          wokwiStatusEl.style.color = "#dc2626";
        }
        phaseBadge.textContent = data.in_dead_time ? "Temps mort (30 ms)..." : (data.speed > 0 ? "Vitesse " + data.speed : "Arrêt");
        ctrlButtons.forEach((btn) => {
          btn.classList.toggle("active", Number(btn.dataset.speed) === data.speed);
        });
        renderRelays(data.relays);
        appendLogs(data.logs);
      } catch (_) {}
    }

    ctrlButtons.forEach((btn) => {
      btn.addEventListener("click", async () => {
        const speed = btn.dataset.speed;
        await fetch("/api/speed?v=" + speed, { method: "POST" });
        await refreshState();
      });
    });

    document.getElementById("reloadUiBtn").addEventListener("click", () => {
      uiFrame.src = "/?t=" + Date.now();
    });

    refreshState();
    setInterval(refreshState, 250);
  </script>
</body>
</html>
"""


class WokwiSerialBridge:
    """Pont TCP minimal (stdlib) vers rfc2217ServerPort de Wokwi."""

    IAC = 0xFF
    SB = 0xFA
    SE = 0xF0
    WILL = 0xFB
    WONT = 0xFC
    DO = 0xFD
    DONT = 0xFE

    def __init__(self, host: str, port: int, on_line) -> None:
        self.host = host
        self.port = port
        self._on_line = on_line
        self._lock = threading.Lock()
        self._sock: socket.socket | None = None
        self._connected = False
        self._stop = threading.Event()
        self._thread = threading.Thread(target=self._run, daemon=True)

    @property
    def target(self) -> str:
        return f"{self.host}:{self.port}"

    @property
    def connected(self) -> bool:
        with self._lock:
            return self._connected

    def start(self) -> None:
        if self.port > 0:
            self._thread.start()

    def stop(self) -> None:
        self._stop.set()
        self._close_socket()

    def _close_socket(self) -> None:
        with self._lock:
            sock = self._sock
            self._sock = None
            was_connected = self._connected
            self._connected = False
        if sock is not None:
            try:
                sock.close()
            except OSError:
                pass
        if was_connected:
            self._on_line(f"Pont Wokwi deconnecte ({self.target})", "deadtime")

    def send_speed(self, speed: int) -> bool:
        if speed < 0 or speed > 3:
            return False
        payload = f"{speed}\n".encode("ascii")
        with self._lock:
            sock = self._sock
            if sock is None:
                return False
            try:
                sock.sendall(payload)
                return True
            except OSError:
                pass
        self._close_socket()
        return False

    def _strip_telnet(self, data: bytes, state: dict[str, int]) -> bytes:
        out = bytearray()
        for b in data:
            mode = state["mode"]
            if mode == 0:
                if b == self.IAC:
                    state["mode"] = 1
                else:
                    out.append(b)
            elif mode == 1:
                if b == self.IAC:
                    out.append(self.IAC)
                    state["mode"] = 0
                elif b == self.SB:
                    state["mode"] = 3
                elif b in (self.WILL, self.WONT, self.DO, self.DONT):
                    state["mode"] = 2
                else:
                    state["mode"] = 0
            elif mode == 2:
                state["mode"] = 0
            elif mode == 3:
                if b == self.IAC:
                    state["mode"] = 4
            elif mode == 4:
                state["mode"] = 0 if b == self.SE else 3
        return bytes(out)

    def _run(self) -> None:
        while not self._stop.is_set():
            try:
                sock = socket.create_connection((self.host, self.port), timeout=1.5)
                sock.settimeout(0.5)
            except OSError:
                self._stop.wait(1.5)
                continue

            with self._lock:
                self._sock = sock
                self._connected = True
            self._on_line(f"Pont Wokwi connecte sur {self.target}", "info")

            telnet_state = {"mode": 0}
            buf = bytearray()
            try:
                while not self._stop.is_set():
                    try:
                        chunk = sock.recv(1024)
                    except socket.timeout:
                        continue
                    if not chunk:
                        break
                    clean = self._strip_telnet(chunk, telnet_state)
                    if not clean:
                        continue
                    buf.extend(clean)
                    while b"\n" in buf:
                        raw_line, _, rest = buf.partition(b"\n")
                        buf = bytearray(rest)
                        text = raw_line.decode("utf-8", errors="replace").strip()
                        if text:
                            self._on_line(f"[Wokwi] {text}", "info")
            except OSError:
                pass
            finally:
                self._close_socket()


class VentilateurSimulator:
    def __init__(self, wokwi_host: str = "127.0.0.1", wokwi_port: int = 4000) -> None:
        self._lock = threading.Lock()
        self._speed = 0
        self._relay_levels = {r["gpio"]: "HIGH" for r in RELAY_DEFS}
        self._in_dead_time = False
        self._transitions = 0
        self._log_seq = 0
        self._logs: deque[dict[str, object]] = deque(maxlen=150)
        self._bridge = WokwiSerialBridge(wokwi_host, wokwi_port, self._add_log)
        self._add_log("--- Demarrage Simulation Locale (Python) ---")
        self._add_log("Etat initial : tous les relais coupes (HIGH)")
        if wokwi_port > 0:
            self._add_log(
                f"Pont Wokwi actif : tentative de connexion vers {self._bridge.target}"
            )
            self._bridge.start()

    def stop(self) -> None:
        self._bridge.stop()

    def _add_log(self, message: str, kind: str = "info") -> None:
        self._log_seq += 1
        now = datetime.now().strftime("%H:%M:%S.%f")[:-3]
        self._logs.append(
            {
                "seq": self._log_seq,
                "time": now,
                "kind": kind,
                "message": message,
            }
        )
        print(f"[{now}] {message}", flush=True)

    def _all_relays_off_locked(self) -> None:
        for gpio in self._relay_levels:
            self._relay_levels[gpio] = "HIGH"

    def apply_speed(self, speed: int) -> bool:
        if speed < 0 or speed > 3:
            return False

        with self._lock:
            self._transitions += 1
            self._all_relays_off_locked()

            if speed > 0:
                self._in_dead_time = True
                self._add_log(
                    f"Temps mort ({int(DEAD_TIME_SEC * 1000)} ms) -> Tous les relais = HIGH",
                    kind="deadtime",
                )
                time.sleep(DEAD_TIME_SEC)

                target = RELAY_DEFS[speed - 1]
                self._relay_levels[target["gpio"]] = "LOW"
                self._in_dead_time = False
                self._add_log(
                    f"Vitesse {speed} active -> Relais {target['name']} "
                    f"(GPIO {target['gpio']}) = ON (LOW)"
                )
            else:
                self._in_dead_time = False
                self._add_log("Arret (0) -> Tous les relais coupes (HIGH)")

            self._speed = speed

        if self._bridge.send_speed(speed):
            self._add_log(f"Commande '{speed}' envoyee a Wokwi ({self._bridge.target})")
        return True

    def status(self) -> dict[str, int]:
        with self._lock:
            return {"speed": self._speed}

    def snapshot(self) -> dict[str, object]:
        with self._lock:
            relays = [
                {
                    "index": r["index"],
                    "name": r["name"],
                    "gpio": r["gpio"],
                    "color": r["color"],
                    "level": self._relay_levels[r["gpio"]],
                }
                for r in RELAY_DEFS
            ]
            return {
                "speed": self._speed,
                "dead_time_ms": int(DEAD_TIME_SEC * 1000),
                "in_dead_time": self._in_dead_time,
                "transitions": self._transitions,
                "wokwi_connected": self._bridge.connected,
                "wokwi_target": self._bridge.target,
                "relays": relays,
                "logs": list(self._logs),
            }


def make_handler(sim: VentilateurSimulator):
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, format: str, *args) -> None:
            # Silence les logs HTTP verbeux; les transitions serie sont deja affichees.
            return

        def _send_bytes(self, status: int, content_type: str, payload: bytes) -> None:
            self.send_response(status)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(payload)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(payload)

        def _send_json(self, status: int, data: object) -> None:
            payload = json.dumps(data, ensure_ascii=False).encode("utf-8")
            self._send_bytes(status, "application/json; charset=utf-8", payload)

        def _send_index_html(self) -> None:
            try:
                html = load_index_html()
            except (OSError, ValueError) as exc:
                self._send_json(
                    HTTPStatus.INTERNAL_SERVER_ERROR,
                    {"error": f"Impossible de charger include/web_ui.h : {exc}"},
                )
                return
            self._send_bytes(HTTPStatus.OK, "text/html; charset=utf-8", html.encode("utf-8"))

        def _handle_set_speed(self, query_params: dict[str, list[str]]) -> None:
            values = query_params.get("v")
            if not values:
                self._send_json(HTTPStatus.BAD_REQUEST, {"error": "Parametre v manquant"})
                return

            raw = values[0]
            if len(raw) != 1 or raw < "0" or raw > "3":
                self._send_json(
                    HTTPStatus.BAD_REQUEST,
                    {"error": "Vitesse invalide (0..3)"},
                )
                return

            sim.apply_speed(ord(raw) - ord("0"))
            self._send_json(HTTPStatus.OK, sim.status())

        def _dispatch(self, method: str) -> None:
            parsed = urlparse(self.path)
            path = parsed.path
            params = parse_qs(parsed.query)

            if path == "/api/speed":
                self._handle_set_speed(params)
                return

            if method == "GET" and path == "/api/status":
                self._send_json(HTTPStatus.OK, sim.status())
                return

            if method == "GET" and path == "/api/sim":
                self._send_json(HTTPStatus.OK, sim.snapshot())
                return

            if method == "GET" and path == "/sim":
                self._send_bytes(
                    HTTPStatus.OK,
                    "text/html; charset=utf-8",
                    SIM_DASHBOARD_HTML.encode("utf-8"),
                )
                return

            if method == "GET" and path == "/":
                self._send_index_html()
                return

            if path.startswith("/api/"):
                self._send_json(HTTPStatus.NOT_FOUND, {"error": "Route API inconnue"})
                return

            self._send_index_html()

        def do_GET(self) -> None:  # noqa: N802
            self._dispatch("GET")

        def do_POST(self) -> None:  # noqa: N802
            self._dispatch("POST")

        def do_PUT(self) -> None:  # noqa: N802
            self._dispatch("PUT")

        def do_DELETE(self) -> None:  # noqa: N802
            self._dispatch("DELETE")

        def do_PATCH(self) -> None:  # noqa: N802
            self._dispatch("PATCH")

    return Handler


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Simulateur local Ventiloconnecter (page web + relais virtuels)."
    )
    parser.add_argument("--host", default="127.0.0.1", help="Adresse d'ecoute (defaut: 127.0.0.1)")
    parser.add_argument("--port", type=int, default=8180, help="Port d'ecoute (defaut: 8180)")
    parser.add_argument("--wokwi-host", default="127.0.0.1", help="Hote RFC2217 Wokwi (defaut: 127.0.0.1)")
    parser.add_argument(
        "--wokwi-port",
        type=int,
        default=4000,
        help="Port RFC2217 Wokwi (defaut: 4000, 0 pour desactiver)",
    )
    args = parser.parse_args()

    # Verifie des le demarrage que include/web_ui.h est lisible
    load_index_html()

    sim = VentilateurSimulator(wokwi_host=args.wokwi_host, wokwi_port=args.wokwi_port)
    server = ThreadingHTTPServer((args.host, args.port), make_handler(sim))
    print(f"Interface web       : http://{args.host}:{args.port}/")
    print(f"Tableau de bord sim : http://{args.host}:{args.port}/sim")
    print(f"Pont Serie Wokwi    : {args.wokwi_host}:{args.wokwi_port}")
    print("Arret : Ctrl+C\n", flush=True)

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nArret du simulateur.")
    finally:
        sim.stop()
        server.server_close()


if __name__ == "__main__":
    main()
