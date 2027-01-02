extends Node2D

const Controls := preload("res://scenes/controls.gd")
const SPAWN := Vector2(370,1536)

@onready var player = $Player
@onready var ui = $Interface
@onready var bridge: StaticBody2D = $Bridge
@onready var target = $Target
@onready var blade_target = $BladeTarget
@onready var label: Label = $Labels/Caption
@onready var beam: CollisionShape2D = $Bridge/Collision
@onready var lever: Node2D = $Lever
var advanced := true
var bridged := false
var bridge_tween: Tween
var resetting := false

func _ready() -> void:
	Controls.setup()
	player.camera.limit_right = 4800
	player.camera.limit_bottom = 2100
	player.inputs_locked = false
	player.vitals.connect(ui.set_vitals)
	player.fell.connect(retry_after_defeat)
	player.rope.pulled.connect(open_bridge)
	set_training(true)
	if "--verify-hero" in OS.get_cmdline_user_args():
		var runner := Node.new()
		runner.set_script(load("res://tests/verify_hero.gd"))
		add_child(runner)

func set_training(active: bool) -> void:
	advanced = active
	if bridge_tween:
		bridge_tween.kill()
	bridged = false
	bridge.rotation = -0.83
	beam.set_deferred("disabled",true)
	player.has_dash = active
	player.has_wall = active
	player.has_vertical = active
	player.has_pogo = active
	player.has_rope = active
	player.has_double_dash = active
	ui.sync_technique_buttons()
	player.restore(SPAWN)
	player.camera.reset_smoothing()
	target.reset()
	blade_target.reset()
	label.text = "LABORATÓRIO DO PROTAGONISTA   ·   %s\nF2 / SHARE volta à Nascente  •  F3 / R3 alterna habilidades  •  R reinicia" % ("Técnicas de teste" if active else "Campanha nova")

func _input(event: InputEvent) -> void:
	if event.is_action_pressed(&"laboratory"):
		get_viewport().set_input_as_handled()
		get_tree().call_deferred("change_scene_to_file","res://scenes/nascente.tscn")
	elif event.is_action_pressed(&"training_mode"):
		set_training(not advanced)
	elif event.is_action_pressed(&"retry"):
		set_training(advanced)

func _physics_process(dt: float) -> void:
	if not is_instance_valid(player):
		return
	var camera: Camera2D = player.camera
	var lead := clampf(player.velocity.x*0.28,-180.0,180.0)
	var drop := clampf(maxf(0.0,player.velocity.y)*0.11,0.0,152.0)
	camera.position = camera.position.lerp(Vector2(lead,-214.0+drop),1.0-exp(-8.0*dt))

func retry_after_defeat() -> void:
	if resetting:
		return
	resetting = true
	await get_tree().create_timer(1.1).timeout
	resetting = false
	if player.health <= 0:
		set_training(advanced)

func open_bridge(anchor: Node2D) -> void:
	if anchor != lever or bridged:
		return
	bridged = true
	bridge_tween = create_tween().set_trans(Tween.TRANS_SINE).set_ease(Tween.EASE_IN_OUT)
	bridge_tween.tween_property(bridge,"rotation",0.0,0.6)
	bridge_tween.tween_callback(beam.set_deferred.bind("disabled",false))
	ui.notify("Contrapeso acionado")
