extends Node

var DEBUG = false


#{source_name: //From which class it is comming from
#	{ key: value } //Variables and their Values of those classes
#	{ key: value }
#source_name:
#	{ key: value }
#	{ key: value }
#}

var log : Dictionary ={} 

var print_interval := 2.0 # alle 2 Sekunden
var time_accumulator := 0.0

func _physics_process(delta):
	if DEBUG:
		time_accumulator += delta
		if time_accumulator >= print_interval:
			print_all()
			time_accumulator = 0.0

func print_all():
	print("-------------------------------")
	for source in log.keys():
		print(source, ":")
		for key in log[source].keys():
			print("  ", key, ": ", log[source][key])
	print("-------------------------------")

func add_log(source: String, key: String, value: String):
	if not log.has(source):
		log[source] = {}
	log[source][key] = value
