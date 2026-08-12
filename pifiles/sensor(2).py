import RPi.GPIO as GPIO
from paho.mqtt import client as mqtt_client
from time import sleep

broker = 'mqttpi.local'
port = 1882
topic = 'pocket_event'
client_id = 'client2'
refreshRate = 100;
blockerNrOfFrames = refreshRate/2

def connect_mqtt():
    status_topic = 'status/pi2'

    def on_connect(client: mqtt_client.Client, _userdata, _flags, reason_code):
        if reason_code == 0:
            print('Successfully connected to broker')
            client.publish(status_topic, payload='connected', qos=2, retain=True)
        else:
            print(f'Failed connecting to broker; reason code: {reason_code}')

    def on_disconnect(_client, _userdata, reason_code):
        print(f'Disconnected from MQTT Broker; reason code: {reason_code}')

    client = mqtt_client.Client(client_id)
    client.on_connect = on_connect
    client.on_disconnect = on_disconnect
    # Use 'last will' message to indicate when client loses connection to broker
    # Note that the broker will only send this once it notices that the client lost connection,
    # which might take some time
    client.will_set(status_topic, payload='connection lost', qos=2, retain=True)

    client.connect(broker, port)
    return client

client = connect_mqtt()

GPIO.setmode(GPIO.BCM)

sensor0detectionBlocked = False
sensor0skipCounter = 0

sensor1detectionBlocked = False
sensor1skipCounter = 0

sensor2detectionBlocked = False
sensor2skipCounter = 0

GPIO.setup(18,GPIO.IN)

GPIO.setup(22, GPIO.IN)
GPIO.setup(27,GPIO.IN)

client.loop_start()
while True:
    #Hole 0
    sensor0 = GPIO.input(18)
    sensor1 = GPIO.input(27)
    sensor2 = GPIO.input(22)

    if sensor0 == 0:
        if sensor0detectionBlocked:
            print("Blocked, not sending")
        else :
            print("Detecting 0, sending to topic ...")
            result = client.publish(topic, '0')
            sensor0detectionBlocked = True
            print("Blocking sensor ... ")
    if sensor1 == 0:
        if sensor1detectionBlocked:
            print("Blocked, not sending")
        else :
            print("Detecting 1, sending to topic ...")
            result = client.publish(topic, '1')
            sensor1detectionBlocked = True
            print("Blocking sensor ... ")
    if sensor2 == 0:
        if sensor2detectionBlocked:
            print("Blocked, not sending")
        else :
            print("Detecting 2, sending to topic ...")
            result = client.publish(topic, '2')
            sensor2detectionBlocked = True
            print("Blocking sensor ... ")

    if sensor0detectionBlocked:
        sensor0skipCounter += 1
        if sensor0skipCounter == 100 :
            print("Resetting sensor 0 blocker")
            sensor0skipCounter = 0
            sensor0detectionBlocked = False

    if sensor1detectionBlocked:
        sensor1skipCounter += 1
        if sensor1skipCounter == 100 :
            print("Resetting sensor 1 blocker")
            sensor1skipCounter = 0
            sensor1detectionBlocked = False

    if sensor2detectionBlocked:
        sensor2skipCounter += 1
        if sensor2skipCounter == 100 :
            print("Resetting sensor 2 blocker")
            sensor2skipCounter = 0
            sensor2detectionBlocked = False
    sleep(1/refreshRate)
