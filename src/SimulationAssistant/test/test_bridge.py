import socket
import time
import unittest
import paho.mqtt.client as mqtt


RECEIVED = []

def on_message(client, userdata, msg):
    RECEIVED.append(msg.payload)


class TestBridge(unittest.TestCase):


    def test_udp_to_mqtt(self):
        # Given
        client = mqtt.Client()
        client.on_message = on_message
        client.connect("localhost", 1883, 60)
        client.subscribe("tracking")
        client.loop_start()

        # When
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.sendto(b"test message", ("localhost", 5005))
        time.sleep(1)

        # Then
        self.assertIn(b"test message", RECEIVED)
        sock.close()
        client.loop_stop()
        client.disconnect()
