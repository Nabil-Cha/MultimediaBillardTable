extends Node

const MQTT_TOPIC := "game/lights"
const BROKER_URL := "tcp://127.0.0.1:1883"

const SCHEMA := 1
const FOUL_PREFIX := "FOUL:"

const MqttScene := preload("res://addons/mqtt/mqtt.tscn")

var mqtt = null
var _last_final_score: int = -1


func _ready() -> void:
	mqtt = MqttScene.instantiate()
	mqtt.client_id = "led_publisher_%d" % randi()
	add_child(mqtt)
	mqtt.connect_to_broker(BROKER_URL)

	SignalBus.display_pottedball.connect(on_ball_potted)
	SignalBus.rule_message.connect(on_rule_message)
	SignalBus.player_won.connect(on_player_won)
	SignalBus.player_lost.connect(on_player_lost)
	SignalBus.activePlayer_changed.connect(on_turn_changed)
	SignalBus.player_color.connect(on_group_assigned)
	SignalBus.send_final_score.connect(on_final_score)


func publish(payload: Dictionary) -> void:
	if mqtt != null:
		mqtt.publish(MQTT_TOPIC, JSON.stringify(payload), false, 0)


func _envelope(type: String) -> Dictionary:
	return { "schema": SCHEMA, "type": type }


func _active_player() -> Dictionary:
	var p = Gamemanager.active_player
	return { "name": p.name, "group": p.own_color }


func on_turn_changed(player_name: String) -> void:
	var msg = _envelope("turn_changed")
	msg["player"] = { "name": player_name, "group": Gamemanager.active_player.own_color }
	publish(msg)


func on_group_assigned(player_name: String, group: String) -> void:
	var msg = _envelope("group_assigned")
	msg["player"] = { "name": player_name, "group": group }
	publish(msg)


func on_ball_potted(potted_ball: Dictionary) -> void:
	var msg = _envelope("ball_potted")
	msg["player"] = _active_player()
	msg["ball"] = { "color": potted_ball["ballColor"], "pocket": int(potted_ball["pocket"]) }
	publish(msg)


func on_rule_message(message: String) -> void:
	if not message.begins_with(FOUL_PREFIX):
		return
	var msg = _envelope("foul")
	msg["player"] = _active_player()
	msg["foul"] = message.substr(FOUL_PREFIX.length())
	publish(msg)


func on_final_score(score: int) -> void:
	_last_final_score = score


func _score_for_name(player_name: String) -> int:
	if Gamemanager.active_player != null and Gamemanager.active_player.name == player_name:
		return Gamemanager.active_player.score
	for player in Gamemanager.players:
		if player.name == player_name:
			return player.score
	return 0


func _resolve_score(player_name: String) -> int:
	if _last_final_score >= 0:
		return _last_final_score
	return _score_for_name(player_name)


func on_player_won(player_name: String) -> void:
	var msg = _envelope("player_won")
	msg["player"] = { "name": player_name }
	msg["score"] = _resolve_score(player_name)
	publish(msg)


func on_player_lost(player_name: String) -> void:
	var msg = _envelope("player_lost")
	msg["player"] = { "name": player_name }
	msg["score"] = _resolve_score(player_name)
	publish(msg)
