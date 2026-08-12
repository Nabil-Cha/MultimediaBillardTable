# Import libraries for socket communication, MQTT messaging,
# environment variables, timing, and non-blocking I/O handling.
import select
import sys
import socket
import paho.mqtt.client as mqtt
import os
import time

# UDP configuration
# Uses environment variables if available, otherwise defaults are used.
UDP_IP = os.getenv("UDP_IP", "0.0.0.0")
UDP_PORT = int(os.getenv("UDP_PORT", 5005))
MQTT_BROKER = os.getenv("MQTT_BROKER", "localhost")
MQTT_PORT = int(os.getenv("MQTT_PORT", 1883))
MQTT_TOPIC = os.getenv("MQTT_TOPIC", "tracking")

def wait_for_mqtt_broker(broker, port=1883, timeout=30):
    """Wait for the MQTT broker to become available."""
    
    start_time = time.time()

    while time.time() - start_time < timeout:
        try:
            client = mqtt.Client()
            client.connect(broker, port, 5)
            client.disconnect()
            print(f"MQTT Broker {broker}:{port} is available")
            return True
        except Exception as e:
            print(f"Waiting for MQTT Broker {broker}:{port}... ({e})")
            time.sleep(2)
    return False

def main():
    # Wait for the MQTT broker before continuing
    print(f"Waiting for MQTT Broker {MQTT_BROKER}:{MQTT_PORT}...")
    if not wait_for_mqtt_broker(MQTT_BROKER, MQTT_PORT):
        print("MQTT Broker is not available!")
        sys.exit(1)

    # Create UDP socket and bind to the specified IP and port.
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind((UDP_IP, UDP_PORT))
    sock.setblocking(False)

    # Initialise MQTT client and set up connection callbacks for better error handling and logging.
    client = mqtt.Client()
    
    # Define MQTT connection callback to log successful connections and failures.
    def on_connect(client, userdata, flags, rc):
        if rc == 0:
            print("Connected to MQTT Broker successfully")
        else:
            print(f"MQTT connection failed: {rc}")

    # Define MQTT disconnection callback to log when the connection is lost.
    def on_disconnect(client, userdata, rc):
        print("MQTT connection disconnected")

    # Set MQTT callbacks for connection and disconnection events.
    client.on_connect = on_connect
    client.on_disconnect = on_disconnect
    
    # Attempt to connect to the MQTT broker and start the network loop.
    try:
        client.connect(MQTT_BROKER, MQTT_PORT, 60)
        client.loop_start()
    except Exception as e:
        print(f"Error connecting to MQTT Broker {MQTT_BROKER}:{MQTT_PORT}: {e}")
        sys.exit(1)

    # Log the startup configuration for clarity.
    print(f"UDP-to-MQTT Bridge started")
    print(f"Listening on UDP {UDP_IP}:{UDP_PORT}")
    print(f"Sending to MQTT Broker {MQTT_BROKER}:{MQTT_PORT}, Topic: {MQTT_TOPIC}")

    # Main loop to listen for UDP packets and publish them to MQTT.
    try:
        while True:
            readable, _, _ = select.select([sock], [], [], 1.0)
            for s in readable:
                try:
                    data, addr = s.recvfrom(4096)
                    print(f"UDP Data received from {addr}: {len(data)} bytes")

                    result = client.publish(MQTT_TOPIC, payload=data, qos=0)
                    if result.rc != 0:
                        print(f"MQTT publish failed: {result.rc}")
                    else:
                        print(f"Data published to MQTT topic '{MQTT_TOPIC}'")
                        
                except Exception as e:
                    print(f"Error processing UDP data: {e}")

    except KeyboardInterrupt:
        print("\nUDP-to-MQTT Bridge stopped by user.")
    except Exception as e:
        print(f"Unexpected error: {e}")
    finally:
        sock.close()
        client.loop_stop()
        client.disconnect()
        sys.exit(0)

# Entry point of the script, calls the main function to start the bridge.
if __name__ == "__main__":
    main()
