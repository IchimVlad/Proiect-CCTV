from flask import Flask, Response, render_template, jsonify, request
import cv2
import urllib.request
import numpy as np
from ultralytics import YOLO
import serial
import time
import atexit
from datetime import datetime
import logging

# ===============================
# CONFIG
# ===============================
ESP32_CAM_IP = "172.20.10.4"
STREAM_URL = f"http://{ESP32_CAM_IP}/stream"
SERIAL_PORT = "COM3"
BAUD_RATE = 115200
CONF_THRESHOLD = 0.5
TARGET_RANGE = 1000
CELL_SIZE = 50
DEATH_ZONE_MIN = 400
DEATH_ZONE_MAX = 600

# ===============================
# YOLO Model
# ===============================
model = YOLO("yolov8n.pt")

# Flask app
app = Flask(__name__)

# Reduce log spam
log = logging.getLogger('werkzeug')
log.setLevel(logging.ERROR)

# ===============================
# Serial init
# ===============================
ser = None
try:
    ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=0.5)
    print(f"[INFO] Serial {SERIAL_PORT} deschis cu succes.")
    time.sleep(3)
except serial.SerialException as e:
    print(f"[ERROR] Nu se poate deschide serial {SERIAL_PORT}: {e}")

# ===============================
# Status JSON
# ===============================
status_data = {
    "persons": 0,
    "last_seen": None,
    "fps": 0,
    "ip": ESP32_CAM_IP,
    "detections": []
}

def close_serial_port():
    global ser
    if ser and ser.is_open:
        ser.close()
        print(f"[INFO] Serial {SERIAL_PORT} închis la ieșirea din aplicație.")

atexit.register(close_serial_port)

frame_counter = 0
fps_start_time = time.time()

# ===============================
# STREAM GENERATOR
# ===============================
def generate_frames():
    global frame_counter, fps_start_time, status_data

    try:
        stream = urllib.request.urlopen(STREAM_URL)
        bytes_data = b''
        print("[INFO] Connected to ESP32 stream.")
    except Exception as e:
        print(f"[ERROR] Cannot connect to ESP32 stream: {e}")
        return

    frame_width = 0

    while True:
        x_scaled = -1
        try:
            bytes_data += stream.read(1024)
            a = bytes_data.find(b'\xff\xd8')
            b = bytes_data.find(b'\xff\xd9')

            if a != -1 and b != -1:
                jpg = bytes_data[a:b+2]
                bytes_data = bytes_data[b+2:]
                frame = cv2.imdecode(np.frombuffer(jpg, dtype=np.uint8), cv2.IMREAD_COLOR)

                if frame is None:
                    continue

                frame = cv2.flip(frame, 1)
                if frame_width == 0:
                    frame_width = frame.shape[1]

                results = model.predict(frame, conf=CONF_THRESHOLD, classes=[0], verbose=False, show=False)
                r = results[0]
                persons_detected = len(r.boxes)
                detections = []

                if persons_detected == 1:
                    box = r.boxes[0].xyxy[0].cpu().numpy()
                    x1, y1, x2, y2 = map(int, box)
                    center_x_pixel = (x1 + x2) // 2

                    x_scaled = int((center_x_pixel / frame_width) * TARGET_RANGE)
                    x_scaled = max(0, min(TARGET_RANGE, x_scaled))

                    cell_index = x_scaled // CELL_SIZE
                    cell_center = (cell_index * CELL_SIZE) + (CELL_SIZE // 2)
                    cell_center = min(cell_center, TARGET_RANGE)

                    if DEATH_ZONE_MIN <= cell_center <= DEATH_ZONE_MAX:
                        print(f"[DEATH ZONE] Persoana în zona moartă ({cell_center}), nu trimit coordonată.")
                    else:
                        if ser:
                            try:
                                ser.write(f"{cell_center}\n".encode('ascii'))
                                print(f"[SERIAL] Trimis: {cell_center}")
                            except Exception as e:
                                print(f"[ERROR SERIAL] {e}")

                    detections.append({
                        "x": float(center_x_pixel / frame.shape[1]),
                        "y": float((y1 + y2) / (2 * frame.shape[0])),
                        "score": float(r.boxes[0].conf[0])
                    })

                frame_counter += 1
                elapsed = time.time() - fps_start_time
                if elapsed >= 1:
                    fps = frame_counter / elapsed
                    frame_counter = 0
                    fps_start_time = time.time()
                    status_data["fps"] = round(fps, 2)

                status_data.update({
                    "persons": persons_detected,
                    "last_seen": datetime.now().isoformat(),
                    "detections": detections
                })

                text = f"Persoane: {persons_detected} | X: {x_scaled}" if x_scaled != -1 else "Așteaptă detecție..."
                cv2.putText(frame, text, (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 0), 2)

                _, buffer = cv2.imencode('.jpg', frame)
                yield (b'--frame\r\nContent-Type: image/jpeg\r\n\r\n' + buffer.tobytes() + b'\r\n')

        except Exception as e:
            print(f"[ERROR STREAM]: {e}")
            continue

# ===============================
# ROUTES
# ===============================
@app.route('/')
def index():
    return render_template('index.html')

@app.route('/status')
def status():
    """
    Endpoint folosit de interfața web pentru actualizarea în timp real
    a stării camerei, FPS, IP, persoane detectate etc.
    """
    return jsonify(status_data)


@app.route('/video_feed')
def video_feed():
    return Response(generate_frames(), mimetype='multipart/x-mixed-replace; boundary=frame')

@app.route('/ptz', methods=['POST'])
def ptz():
    try:
        data = request.get_json(force=True)
        action = str(data.get('action', '')).strip().lower()  # 🔥 citim 'action'

        if action not in ['stanga', 'home', 'dreapta']:
            print(f"[EROARE] Comandă invalidă: {action}")
            return ("", 400)

        if ser and ser.is_open:
            ser.write(f"{action}\n".encode('ascii'))  # trimite exact textul
            ser.flush()
            print(f"[SERIAL]{action}")
            return ("", 204)
        else:
            print("[EROARE] Port serial închis.")
            return ("", 500)

    except Exception as e:
        print(f"[EROARE /ptz]: {e}")
        return ("", 400)

    
# ===============================
# MAIN
# ===============================
if __name__ == "__main__":
    app.run(host='0.0.0.0', port=5000, debug=True, use_reloader=False)
