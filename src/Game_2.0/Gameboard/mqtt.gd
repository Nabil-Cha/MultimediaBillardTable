extends Node2D

var mqtt = null
var received_message_count = 0
var thread: Thread

signal data_received(data : Dictionary)

func _ready():
	mqtt = $MQTT_Addon
	mqtt.client_id = "s%d" % randi()
	mqtt.connect_to_broker("tcp://localhost:1883")
	await get_tree().create_timer(3).timeout
	mqtt.subscribe("tracking", 0)
	print("mqtt ready")
	

func _on_mqtt_addon_received_message(topic: Variant, message: Variant) -> void:
	received_message_count += 1
	data_received.emit(message)
