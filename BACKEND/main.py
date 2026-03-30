from flask import Flask, jsonify
import paho.mqtt.client as mqtt
import json
import os
from database import create_table, insert_sensor_data
import time

app = Flask(__name__)

# MQTT Configuration
MQTT_BROKER = os.getenv('MQTT_BROKER', 'localhost')
MQTT_PORT = int(os.getenv('MQTT_PORT', 1883))
MQTT_TOPIC = 'p1/esp32/sensores'

# MQTT Client
mqtt_client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION1)

def on_connect(client, userdata, flags, rc):
    if rc == 0:
        print(f"Connected to MQTT broker")
        client.subscribe(MQTT_TOPIC)
        print(f"Subscribed to topic: {MQTT_TOPIC}")
    else:
        print(f"Failed to connect to MQTT broker with result code {rc}")

def on_disconnect(client, userdata, rc):
    if rc != 0:
        print(f"Disconnected from MQTT broker with code {rc}")

def on_message(client, userdata, msg):
    try:
        payload = json.loads(msg.payload.decode())
        umidade = payload.get('umidade')
        temperatura = payload.get('temperatura')
        chama = payload.get('chama')
        gas = payload.get('gas')
        
        if None in [umidade, temperatura, chama, gas]:
            print("Invalid payload: missing fields")
            return
        
        insert_sensor_data(umidade, temperatura, chama, gas)
        print(f"Data inserted: {payload}")
    except json.JSONDecodeError:
        print("Invalid JSON received")
    except Exception as e:
        print(f"Error processing message: {e}")

def on_log(client, userdata, level, buf):
    print(f"MQTT: {buf}")

mqtt_client.on_connect = on_connect
mqtt_client.on_disconnect = on_disconnect
mqtt_client.on_message = on_message
# Uncomment for debugging:
# mqtt_client.on_log = on_log

@app.route('/')
def index():
    return jsonify({"message": "Backend is running"})

def connect_mqtt_with_retry(max_retries=5):
    """Attempt to connect to MQTT broker with retries"""
    for attempt in range(max_retries):
        try:
            print(f"Attempting to connect to MQTT broker at {MQTT_BROKER}:{MQTT_PORT} (attempt {attempt + 1}/{max_retries})")
            mqtt_client.connect(MQTT_BROKER, MQTT_PORT, 60)
            mqtt_client.loop_start()
            return True
        except Exception as e:
            print(f"Connection attempt {attempt + 1} failed: {e}")
            if attempt < max_retries - 1:
                time.sleep(2)
    
    print(f"Failed to connect to MQTT broker after {max_retries} attempts")
    return False

if __name__ == "__main__":
    try:
        # Create database table
        print("Initializing database...")
        create_table()
        print("Database initialized successfully")
    except Exception as e:
        print(f"Warning: Database initialization failed: {e}")
    
    # Connect to MQTT broker
    mqtt_connected = connect_mqtt_with_retry()
    
    if mqtt_connected:
        print("Backend is running and connected to MQTT")
    else:
        print("Backend is running but MQTT connection failed. Ensure broker is available.")
    
    # Run Flask app
    app.run(debug=False, host='0.0.0.0', port=5000)
 