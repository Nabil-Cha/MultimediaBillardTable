import unittest
from unittest.mock import patch, MagicMock
from bridge.udp_to_mqtt import wait_for_mqtt_broker

import os
import importlib
import bridge.udp_to_mqtt as bridge_module


class TestWaitForMqttBroker(unittest.TestCase):


    @patch('bridge.udp_to_mqtt.mqtt.Client')
    def test_returns_true_when_broker_available(self, client_mock):
        """
        Test that wait_for_mqtt_broker returns True when the broker is available.
        """
        # Given

        # When
        result = wait_for_mqtt_broker("localhost", 1883, timeout=5)

        # Then
        self.assertEqual(result, True)



    @patch('bridge.udp_to_mqtt.mqtt.Client')
    @patch('bridge.udp_to_mqtt.time.sleep', return_value=None)  # Mock sleep to speed up the test
    @patch('bridge.udp_to_mqtt.time.time', return_value=0)
    def test_returns_false_when_broker_not_available(self, time_time_mock, time_sleep_mock, client_mock):
        """
        Test that wait_for_mqtt_broker returns False when the broker is not available.
        """
        # Given
        client_mock.return_value.connect.side_effect = Exception('No broker available')
        time_time_mock.side_effect = [0, 10]

        # When
        result = wait_for_mqtt_broker("invalid_host", 1883, timeout=5)

        # Then
        self.assertEqual(result, False)

    def test_default_values_when_no_env_vars_set(self):
        """
        Test that when no environment variables are set, the default values are used.
        """
        # Given
        os.environ.pop("MQTT_BROKER", None)
        os.environ.pop("MQTT_PORT", None)
        os.environ.pop("MQTT_TOPIC", None)
        os.environ.pop("UDP_IP", None)
        os.environ.pop("UDP_PORT", None)

        # When
        importlib.reload(bridge_module)

        # Then
        self.assertEqual(bridge_module.MQTT_BROKER, "localhost")
        self.assertEqual(bridge_module.MQTT_PORT, 1883)
        self.assertEqual(bridge_module.MQTT_TOPIC, "tracking")
        self.assertEqual(bridge_module.UDP_IP, "0.0.0.0")
        self.assertEqual(bridge_module.UDP_PORT, 5005)

    def test_custom_values_when_env_vars_set(self):
        """
        Test that when a custom environment variables are set, the custom values are used.
        """
        # Given
        os.environ["MQTT_BROKER"] = "custom_broker"
        os.environ["MQTT_PORT"] = "1234"
        os.environ["MQTT_TOPIC"] = "custom_topic"
        os.environ["UDP_PORT"] = "1234"
        os.environ["UDP_IP"] = "1.2.3.4"


        # When
        importlib.reload(bridge_module)

        # Then
        self.assertEqual(bridge_module.MQTT_BROKER, "custom_broker")
        self.assertEqual(bridge_module.MQTT_PORT, 1234)
        self.assertEqual(bridge_module.MQTT_TOPIC, "custom_topic")
        self.assertEqual(bridge_module.UDP_IP, "1.2.3.4")
        self.assertEqual(bridge_module.UDP_PORT, 1234)