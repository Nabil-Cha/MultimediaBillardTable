# Simulation Assistant Documentation

The Simulation Assistant is a temporary utility script designed to improve the performance of a simulation environment by enabling higher frame transmission rates.

## Problem Background

Due to a known issue in the simulation, sending frames at more than **6 frames per second** causes the simulation to crash. However, this issue does **not** occur when using **UDP** for communication.

To work around this, the Simulation Assistant receives simulation frames via **UDP** and then forwards them to the main game using **MQTT**. This approach allows for a higher send rate, which significantly improves the responsiveness and usability of the simulation.

> This is a **temporary workaround**. Once the underlying issue in the simulation is fixed, this folder and script can be safely deleted.

## How to use

### Option 1: Using Docker

1. **Start docker**  
   
2. **Build the container**    
   (Only required once)
   ```
   docker-compose build
   ```

3. **Start the container**
   ```
   docker-compose up
   ```

4. **Launch the simulation**  
   Ensure the `use_udp` setting is enabled in your simulation code
   - Open `src/Simulation/scenes/DataSender.gd`
   - Set:
   ```
   var use_udp := true 
   ```
5. **Start the game**  
   With everything running, the game will now receive data via MQTT, using the improved frame rate.
    

### Option 2: Running Locally (Without Docker)

Skip steps 1, 2 and 3 and replace them with the following steps:

1. **Start a local MQTT broker**  
   For example, using [Mosquitto](https://mosquitto.org/)
   ```
   mosquitto
   ```
2. **Run the UDP-to-MQTT bridge script**  
   This script listens for UDP packets and forwards them via MQTT
   ```
   python bridge/udp_to_mqtt.py
   ```

## Running the Tests
 
The integration test verifies that the bridge correctly forwards UDP packets to MQTT.
 
### Prerequisites
 
- Mosquitto running on `localhost:1883`
- The bridge running in a separate terminal
### Steps
 
1. **Start Mosquitto**
   ```
   net start mosquitto
   ```
 
2. **Start the bridge**
   ```
   python bridge/udp_to_mqtt.py
   ```
 
3. **Run the tests**
   ```
   python -m unittest -v test/test_bridge.py
   ```
 
### Expected output
 
```
test_udp_to_mqtt (test.test_bridge.TestBridge) ... ok
 
Ran 1 test in 1.0s
 
OK
```

### Unit Tests

The unit tests verify the individual components of `udp_to_mqtt.py` in isolation, without needing a real MQTT broker or network.

#### Prerequisites

No prerequisites. The unit tests use mocks and do not require Mosquitto, Docker, or the physical table.

#### Steps

1. **Run the tests**
   ```
   python -m pytest test/test_udp_to_mqtt_unit.py -v
   ```

#### Expected output

```
test/test_udp_to_mqtt_unit.py::TestWaitForMqttBroker::test_custom_values_when_env_vars_set PASSED
test/test_udp_to_mqtt_unit.py::TestWaitForMqttBroker::test_default_values_when_no_env_vars_set PASSED
test/test_udp_to_mqtt_unit.py::TestWaitForMqttBroker::test_returns_false_when_broker_not_available PASSED
test/test_udp_to_mqtt_unit.py::TestWaitForMqttBroker::test_returns_true_when_broker_available PASSED

4 passed in 0.10s
```