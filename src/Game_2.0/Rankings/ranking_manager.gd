extends Node

const RANKING_PATH := "user://ranking.json"

# Ein negativer score wird als default gewertet
# Dann werden die Anzahl der Gewinne eines Spielers gezählt
func add_entry(mode: String, player_name: String, score: int) -> void:
	var ranking := _load_ranking_data()
	if not ranking.has(mode):
		return

	var mode_ranking = ranking[mode]
	
	if score < 0:
		var found := false
		for player_data in mode_ranking:
			if player_data.get("name", "") == player_name:
				player_data["score"] += 1
				found = true
				break
		if not found:
			mode_ranking.append({ "name": player_name, "score": 1 })
	else:
		var found := false
		for player_data in mode_ranking:
			if player_data.get("name", "") == player_name:
				if player_data.get("score", "") < score:
					player_data["score"] = score
					found = true
					break
				else:
					pass
		if found == false:
			mode_ranking.append({ "name": player_name, "score": score })

	ranking[mode] = mode_ranking
	_save_ranking_data(ranking)



func load_entries(mode: String) -> Array:
	var ranking := _load_ranking_data()

	if not ranking.has(mode):
		print("Keine Ranking-Daten für Modus: ", mode)
		return []

	var players = ranking[mode]

	players = players.filter(func(p):
		return p.has("name") and p.has("score") and typeof(p["score"]) in [TYPE_INT, TYPE_FLOAT]
	)

	players.sort_custom(func(a, b): return a["score"] > b["score"])

	return players


func _load_ranking_data() -> Dictionary:
	if FileAccess.file_exists(RANKING_PATH):
		var file = FileAccess.open(RANKING_PATH, FileAccess.READ)
		if file:
			var result = JSON.parse_string(file.get_as_text())
			file.close()
			if typeof(result) == TYPE_DICTIONARY:
				return result
			else:
				print("Ranking-JSON ist kein Dictionary!")
	return {} 


func _save_ranking_data(data: Dictionary) -> void:
	var file = FileAccess.open(RANKING_PATH, FileAccess.WRITE)
	if file:
		file.store_string(JSON.stringify(data, "\t"))
		file.close()
	else:
		print("Fehler beim Schreiben in Ranking-Datei")
