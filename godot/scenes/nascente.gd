extends Node2D

const Controls := preload("res://scenes/controls.gd")
const RoomEffects := preload("res://scenes/environment.gd")
const CINEMA := preload("res://scenes/opening.tres")
const IDLE_NPC := preload("res://art/npc/idle.png")
const TALK_NPC := preload("res://art/npc/talk.png")
const SAVE := "user://nascente_godot.cfg"
const INTERACTIONS := {
	"npc": ["Conversar com o Peregrino", Vector2.ZERO],
	"bench": ["Descansar", Vector2(624,1456)],
	"dash": ["Inspecionar o fio da corrente", Vector2(1424,1248)],
	"feather": ["Recolher Pluma de Pedra", Vector2(2576,480)],
}

@onready var player = $Player
@onready var casco = $Casco
@onready var npc: Sprite2D = $Peregrino
@onready var ui = $Interface
@onready var opening: AnimationPlayer = $Opening

var seen := false
var intro := false
var checkpoint := Vector2(288,1456)
var flags: Dictionary = {}
var active_marker := ""
var save_path := SAVE
var feather: Sprite2D

func _ready() -> void:
	Controls.setup()
	if not get_tree().has_meta(&"opened_hero_lab") and ("--lab" in OS.get_cmdline_user_args() or "--verify-hero" in OS.get_cmdline_user_args()):
		get_tree().set_meta(&"opened_hero_lab",true)
		get_tree().call_deferred("change_scene_to_file","res://scenes/hero_lab.tscn")
		return
	var ring := get_node_or_null("Markers/AnelDeCorda13")
	if ring:
		ring.add_to_group(&"rope_anchor")
	if "--verify" in OS.get_cmdline_user_args():
		save_path = "user://verify_nascente.cfg"
	RoomEffects.build(self)
	casco.player = player
	player.vitals.connect(ui.set_vitals)
	player.fell.connect(player_fell)
	ui.dialogue_ended.connect(close_dialogue)
	ui.story_flags_changed.connect(write_save)
	read_save()
	ui.sync_technique_buttons()
	spawn_feather()
	if seen:
		player.restore(checkpoint)
		player.inputs_locked = false
	else:
		intro = true
		player.inputs_locked = true
		ui.set_intro(true)
		opening.add_animation_library(&"",CINEMA)
		opening.animation_finished.connect(func(_finished: StringName): finish_intro())
		opening.play(&"arrival")
		ui.show_hint("E / △ / toque para pular",false)
	if "--verify" in OS.get_cmdline_user_args():
		var checks := Node.new()
		checks.set_script(load("res://tests/verify.gd"))
		add_child(checks)

func opening_pose(clip: StringName) -> void:
	player.play_visual(clip)
	player.art.speed_scale = 0.62 if clip == &"walk" else 1.0

func finish_intro() -> void:
	if not intro:
		return
	intro = false
	opening.stop(true)
	player.position = Vector2(347,1456)
	npc.position = Vector2(432,1456)
	npc.texture = IDLE_NPC
	player.play_visual(&"idle")
	player.inputs_locked = false
	ui.set_intro(false)
	seen = true
	write_save()

func _input(event: InputEvent) -> void:
	if not intro and not player.inputs_locked and event.is_action_pressed(&"laboratory"):
		get_viewport().set_input_as_handled()
		get_tree().call_deferred("change_scene_to_file","res://scenes/hero_lab.tscn")

func _unhandled_input(event: InputEvent) -> void:
	if intro and (event.is_action_pressed(&"cancel") or event.is_action_pressed(&"interact") 			or (event is InputEventScreenTouch and event.pressed)):
		finish_intro()
		get_viewport().set_input_as_handled()
		return
	if event.is_action_pressed(&"retry") and player.health <= 0:
		respawn()
	elif event.is_action_pressed(&"interact") and not player.inputs_locked:
		interact_at_marker()

func _physics_process(_dt: float) -> void:
	if intro or player.inputs_locked or player.health <= 0:
		return
	active_marker = ""
	var best := 171.0 * 171.0
	for key in INTERACTIONS:
		if (key == "dash" and player.has_dash) or (key == "feather" and flags.has("pluma")):
			continue
		var p: Vector2 = npc.position if key == "npc" else INTERACTIONS[key][1]
		var distance: float = player.position.distance_squared_to(p)
		if distance < best and absf(player.position.y-p.y) < 92:
			best = distance
			active_marker = key
	ui.show_hint("" if active_marker.is_empty() else INTERACTIONS[active_marker][0])
	player.camera.position.x = move_toward(player.camera.position.x, clampf(player.velocity.x*0.17,-106,106),8)

func interact_at_marker() -> void:
	match active_marker:
		"bench":
			checkpoint = Vector2(624,1456)
			player.restore(checkpoint)
			casco.reset()
			$Props/recompensas_banco_apagado624.texture = preload("res://art/environment/recompensas_banco_aceso.png")
			ui.notify("Descanso registrado")
			write_save()
		"npc":
			player.inputs_locked = true
			player.velocity = Vector2.ZERO
			player.stop_attack()
			player.play_visual(&"idle")
			npc.texture = TALK_NPC
			ui.begin_dialogue(flags)
		"dash":
			player.has_dash = true
			ui.sync_technique_buttons()
			ui.notify("Passo da Corrente")
			write_save()
		"feather":
			flags["pluma"] = true
			player.maximum = 6
			player.health = 6
			ui.set_vitals(player.health,player.maximum,player.lume)
			feather.hide()
			ui.notify("Pluma de Pedra")
			write_save()

func spawn_feather() -> void:
	feather = Sprite2D.new()
	feather.texture = preload("res://art/ui/pena_cheia.png")
	feather.position = Vector2(2576,405)
	feather.scale = Vector2(0.27,0.27)
	feather.modulate = Color(1.0,0.91,0.68,1.0)
	add_child(feather)
	feather.visible = not flags.has("pluma")
	var floating := create_tween().set_loops().set_trans(Tween.TRANS_SINE)
	floating.tween_property(feather,"position:y",390.0,1.3)
	floating.tween_property(feather,"position:y",405.0,1.3)

func close_dialogue() -> void:
	player.inputs_locked = false
	npc.texture = IDLE_NPC

func player_fell() -> void:
	ui.show_hint("")
	ui.notify("Travessia interrompida")
	get_tree().create_timer(1.3).timeout.connect(func():
		if player.health <= 0:
			respawn()
	)

func respawn() -> void:
	player.restore(checkpoint)
	player.camera.reset_smoothing()
	casco.reset()

func read_save() -> void:
	var file := ConfigFile.new()
	if file.load(save_path) != OK:
		return
	seen = file.get_value("nascente","seen",false)
	var position_on_disk: Vector2 = file.get_value("nascente","checkpoint",Vector2(288,1456))
	if position_on_disk in [Vector2(288,1456),Vector2(624,1456)]:
		checkpoint = position_on_disk
	player.has_dash = file.get_value("nascente","dash",false)
	flags = file.get_value("nascente","flags",{})
	player.maximum = 6 if flags.has("pluma") else 5

func write_save() -> void:
	var file := ConfigFile.new()
	file.set_value("nascente","seen",seen)
	file.set_value("nascente","checkpoint",checkpoint)
	file.set_value("nascente","dash",player.has_dash)
	file.set_value("nascente","flags",flags)
	if file.save(save_path) != OK:
		ui.notify("Falha ao registrar progresso")
