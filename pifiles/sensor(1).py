import RPi.GPIO as GPIO
from paho.mqtt import client as mqtt_client
from time import sleep

broker = 'mqttpi.local'
port = 1882
topic = 'pocket_event'
client_id = 'client1'
refreshRate = 100;
blockerNrOfFrames = refreshRate/2

def connect_mqtt():
    status_topic = 'status/pi1'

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

sensor3detectionBlocked = False
sensor3skipCounter = 0

sensor4detectionBlocked = False
sensor4skipCounter = 0

sensor5detectionBlocked = False
sensor5skipCounter = 0

GPIO.setup(18,GPIO.IN)

GPIO.setup(22, GPIO.IN)
GPIO.setup(27,GPIO.IN)

client.loop_start()
while True:
    #Hole 0
    sensor3 = GPIO.input(18)
    sensor4 = GPIO.input(27)
    sensor5 = GPIO.input(22)

    if sensor3 == 0:
        if sensor3detectionBlocked:
            print("Blocked, not sending")
        else :
            print("Detecting 3, sending to topic ...")
            result = client.publish(topic, '3')
            sensor3detectionBlocked = True
            print("Blocking sensor ... ")
    if sensor4 == 0:
        if sensor4detectionBlocked:
            print("Blocked, not sending")
        else :
            print("Detecting 4, sending to topic ...")
            result = client.publish(topic, '4')
            sensor4detectionBlocked = True
            print("Blocking sensor ... ")
    if sensor5 == 0:
        if sensor5detectionBlocked:
            print("Blocked, not sending")
        else :
            print("Detecting 5, sending to topic ...")
            result = client.publish(topic, '5')
            sensor5detectionBlocked = True
            print("Blocking sensor ... ")

    if sensor3detectionBlocked:
        sensor3skipCounter += 1
        if sensor3skipCounter == 100 :
            print("Resetting sensor 3 blocker")
            sensor3skipCounter = 0
            sensor3detectionBlocked = False

    if sensor4detectionBlocked:
        sensor4skipCounter += 1
        if sensor4skipCounter == 100 :
            print("Resetting sensor 4 blocker")
            sensor4skipCounter = 0
            sensor4detectionBlocked = False

    if sensor5detectionBlocked:
        sensor5skipCounter += 1
        if sensor5skipCounter == 100 :
            print("Resetting sensor 5 blocker")
            sensor5skipCounter = 0
            sensor5detectionBlocked = False
    sleep(1/refreshRate)
