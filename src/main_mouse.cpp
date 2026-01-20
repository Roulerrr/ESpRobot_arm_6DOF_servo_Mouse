#include <Arduino.h>
#include <WiFi.h>
#include <ESP32Servo.h>
#include <WebServer.h>


WebServer server(80);

Servo servos[6];

int servoPins[6] = {13, 12, 14, 27, 26, 25};

const char* ssid = "OPPO A53";
const char* password ="0825680994";




void handelRoot() {
  String html = R"rawliteral(

  <!DOCTYPE html>
  <head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>ESP32 Servo Control</title>
    <style>
      :root {
        --bg: #0f172a;
        --card: #1e293b;
        --accent: #22d3ee;
        --text: #e5e7eb;
        --muted: #94a3b8;
      }

      * {
        box-sizing: border-box;
        font-family: system-ui, -apple-system, sans-serif;
      }

      body {
        margin: 0;
        background: var(--bg);
        color: var(--text);
      }

      header {
        padding: 16px 20px;
        background: #020617;
        border-bottom: 1px solid #1e293b;
      }

      header h1 {
        font-size: 18px;
        margin: 0;
      }

      header span {
        font-size: 12px;
        color: var(--accent);
      }

      main {
        display: grid;
        grid-template-columns: 1fr 1fr;
        gap: 16px;
        padding: 16px;
      }

      .card {
        background: var(--card);
        border-radius: 12px;
        padding: 16px;
      }

      .card h2 {
        margin-top: 0;
        font-size: 14px;
        color: var(--muted);
        letter-spacing: 1px;
      }

      /* ---------- Joystick ---------- */
      #joy {
        width: 220px;
        height: 220px;
        background: #020617;
        border-radius: 50%;
        position: relative;
        touch-action: none;
        margin: 20px auto;
        border: 2px solid var(--accent);
      }

      #stick {
        width: 64px;
        height: 64px;
        background: var(--accent);
        border-radius: 50%;
        position: absolute;
        left: 78px;
        top: 78px;
        opacity: 0.85;
      }

      /* ---------- Sliders ---------- */
      .joint {
        margin-bottom: 16px;
      }

      .joint label {
        display: block;
        font-size: 13px;
        margin-bottom: 6px;
        color: var(--muted);
      }

      input[type=range] {
        width: 100%;
        accent-color: var(--accent);
      }

      footer {
        padding: 12px 16px;
        font-size: 12px;
        color: var(--muted);
        border-top: 1px solid #1e293b;
        text-align: center;
      }

      @media (max-width: 768px) {
        main {
          grid-template-columns: 1fr;
        }
      }
    </style>
  </head>

  <body>
    <header>
      <h1>ESP32 ROBOT ARM CONTROLLER</h1>
    <span id="wifiStatus">Connected WiFi</span>
    </header>

    <main>
      <!-- Joystick Panel -->
      <div class="card">
        <h2>ARM MOVEMENT</h2>
        <div id="joy">
          <div id="stick"></div>
        </div>
        <p style="text-align:center;font-size:12px;color:#94a3b8">
          Base / Shoulder
        </p>
      </div>

      <!-- Joint Control -->
      <div class="card">
        <h2>JOINT CONTROL</h2>

        <div class="joint">
          <label>Elbow</label>
          <input type="range" min="0" max="180" value="90" id="elbow">
        </div>

        <div class="joint">
          <label>Wrist</label>
          <input type="range" min="0" max="180" value="90" id="wrist">
        </div>

        <div class="joint">
          <label>WristRoll</label>
          <input type="range" min="0" max="180" value="90" id="wristRoll">
        </div>

        <div class="joint">
          <label>Gripper</label>
          <input type="range" min="0" max="180" value="90" id="gripper">
        </div>
      </div>
    </main>

    <footer>
      Robot Control Panel • ESP32 Web Interface
    </footer>

  <script>
    const joy = document.getElementById('joy');
    const stick = document.getElementById('stick');
    const elbowSlider = document.getElementById('elbow');
    const wristSlider = document.getElementById('wrist');
    const wristrollSlider = document.getElementById('wristRoll');
    const gripperSlider = document.getElementById('gripper');

    const wifiStatus = document.getElementById('wifiStatus'); 

    const center = 110;
    let lastX = 90;
    let lastY = 90;


    function updateWiFiStatus() {
      fetch("/status")
        .then(res => res.json())
        .then(data => {
          if (data.connected) {
          wifiStatus.textContent = `Connected (${data.ip})`;
          wifiStatus.style.color = "#06e62b";
          } else {
            wifiStatus.textContent = `Connected (${data.ip})`;
            wifiStatus.style.color = "red";
          }
        })
          .catch(() => {
          wifiStatus.textContent = "ESP32 Offline";
          wifiStatus.style.colr = "orange";
          
          })
    
    }
    updateWiFiStatus();
    setInterval(updateWiFiStatus, 2000);

    function map(v, in_min, in_max, out_min, out_max) {
      return (v - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
    }

    function moveJoystick(clientX, clientY) {
      let rect = joy.getBoundingClientRect();
      let x = clientX - rect.left;
      let y = clientY - rect.top;

      x = Math.max(0, Math.min(220, x));
      y = Math.max(0, Math.min(220, y));

      let dx = x - center;
      let dy = y - center;

      const deadZone = 10;
      if (Math.abs(dx) < deadZone) dx = 0;
      if (Math.abs(dy) < deadZone) dy = 0;

      stick.style.left = (center + dx - 32) + "px";
      stick.style.top  = (center + dy - 32) + "px";

      let base = Math.round(map(dx, -110, 110, 0, 180));
      let shoulder = Math.round(map(dy, -110, 110, 0, 180));

      if (base !== lastX) {
        fetch(`/setServo?id=0&angle=${base}`);
        lastX = base;
      }
      if (shoulder !== lastY) {
        fetch(`/setServo?id=1&angle=${shoulder}`);
        lastY = shoulder;
      }
    }

    function resetStick() {
    stick.style.left = "78px";
    stick.style.top  = "78px";
    }

    joy.addEventListener("touchmove", e => {
    e.preventDefault();
    let t = e.touches[0];
    moveJoystick(t.clientX, t.clientY);
    });

    joy.addEventListener("touchend", () => {
      stick.style.left = "78px";
      stick.style.top  = "78px";
    });

    elbowSlider.oninput = () => {
      fetch(`/setServo?id=2&angle=${elbowSlider.value}`);
    };

    wristSlider.oninput = () => {
      fetch(`/setServo?id=3&angle=${wristSlider.value}`);
    };

    wristrollSlider.oninput = () => {
      fetch(`/setServo?id=4&angle=${wristrollSlider.value}`);
    };

    gripperSlider.oninput = () => {
      fetch(`/setServo?id=5&angle=${gripperSlider.value}`);
    };

    let mouseDown = false;

    joy.addEventListener("mousedown", e => {
    mouseDown = true;
    moveJoystick(e.clientX, e.clientY);
    });

    document.addEventListener("mousemove", e => {
    if (!mouseDown) return;
    moveJoystick(e.clientX, e.clientY);
    });

    document.addEventListener("mouseup", () => {
    mouseDown = false;
    resetStick();
    });

  </script>

  </body>
  </html>
  
  
  
  )rawliteral";
  server.send(200, "text/html", html);
}

void handleSet() {
  int id = server.arg("id").toInt();
  int angle = server.arg("angle").toInt();
  angle = constrain(angle, 0, 180);
  if (id >=0 && id < 6) {
    servos[id].write(angle);
    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Invalid Servo ID");
  }
}

void handleStatus() {
  String json = "{";
  json += "\"connected\":";
  json += (WiFi.status() == WL_CONNECTED ? "true" : "false");
  json += ",";
  json += "\"ip\":\"";
  json += WiFi.localIP().toString();
  json += "\"";
  json += "}";

  server.send(200, "application/json", json);
}


void setup() {
  Serial.begin(115200, SERIAL_8N1);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print("WiFi Connecting... ");
    delay(300);
    Serial.print(".");
  }

  for (int i = 0; i < 6; i++) {
    servos[i].attach(servoPins[i]);
    servos[i].write(90); // Initial position
  }
  Serial.println();
  Serial.println("WiFi Connected!");
  Serial.print("IP Address: ");
  Serial.print(WiFi.localIP());
  server.on("/", handelRoot);
  server.on("/setServo", handleSet);
  server.on("/status", handleStatus);
  server.begin();
  Serial.println("HTTP server started");
  server.onNotFound([]() {
  Serial.print("404 Not Found: ");
  Serial.println(server.uri());
  server.send(404, "text/plain", "Not found");
});


}

void loop() {
  server.handleClient();

  
}

