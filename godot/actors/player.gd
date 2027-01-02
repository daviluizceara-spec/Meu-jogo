extends CharacterBody2D

signal vitals(health: int, maximum: int, lume: int)
signal fell

const SPEED := 600.0
const JUMP := -1250.0
const GRAVITY_UP := 2600.0
const GRAVITY_DOWN := 3030.0

@onready var art: AnimatedSprite2D = $Art
@onready var sword: Area2D = $Sword
@onready var attack_clock: AnimationPlayer = $AttackClock
@onready var camera: Camera2D = $Camera2D

var health := 5
var maximum := 5
var lume := 2
var has_dash := false
var inputs_locked := true
var facing := 1
var coyote := 0.0
var jump_buffer := 0.0
var dash_time := 0.0
var dash_cooldown := 0.0
var dash_used := false
var immune := 0.0
var stun := 0.0
var land_pose := 0.0
var heal_time := 0.0
var attack_active := false
var strike_targets: Dictionary = {}

func _physics_process(dt: float) -> void:
	if inputs_locked or health <= 0:
		return
	var axis := Input.get_axis(&"left", &"right")
	var grounded := is_on_floor()
	coyote = 0.10 if grounded else maxf(0.0, coyote - dt)
	jump_buffer = 0.117 if Input.is_action_just_pressed(&"jump") else maxf(0.0, jump_buffer - dt)
	dash_time = maxf(0.0, dash_time - dt)
	dash_cooldown = maxf(0.0, dash_cooldown - dt)
	stun = maxf(0.0, stun - dt)
	immune = maxf(0.0, immune - dt)
	land_pose = maxf(0.0, land_pose - dt)
	art.modulate.a = 0.62 if immune > 0.0 and int(immune * 16) % 2 == 1 else 1.0
	if grounded and dash_time <= 0.0:
		dash_used = false
	if stun <= 0.0 and dash_time <= 0.0:
		if absf(axis) > 0.12 and not attack_clock.is_playing():
			face_direction(-1 if axis < 0.0 else 1)
		if jump_buffer > 0.0 and coyote > 0.0:
			velocity.y = JUMP
			jump_buffer = 0.0
			coyote = 0.0
		if Input.is_action_just_pressed(&"dash") and has_dash and not dash_used and dash_cooldown <= 0.0:
			stop_attack()
			dash_used = true
			dash_time = 0.17
			dash_cooldown = 0.37
		if Input.is_action_just_pressed(&"attack") and not attack_clock.is_playing():
			strike_targets.clear()
			attack_clock.play(&"strike")
			play_visual(&"attack", true)
	if dash_time > 0.0:
		velocity = Vector2(facing * 1670.0, 0.0)
	else:
		velocity.y = minf(velocity.y + (GRAVITY_UP if velocity.y < 0.0 else GRAVITY_DOWN) * dt, 1580.0)
		if velocity.y < -565.0 and not Input.is_action_pressed(&"jump"):
			velocity.y = -565.0
		var acceleration := 7800.0 if grounded else 7600.0
		if absf(axis) < 0.07:
			acceleration = 9200.0 if grounded else 4800.0
		elif signf(axis) != signf(velocity.x):
			acceleration = 12000.0 if grounded else 10000.0
		if stun <= 0.0:
			velocity.x = move_toward(velocity.x, axis * SPEED, acceleration * dt)
		else:
			velocity.x = move_toward(velocity.x, 0.0, 1850.0 * dt)
	move_and_slide()
	if not grounded and is_on_floor():
		land_pose = 0.11
	if attack_active:
		for area in sword.get_overlapping_areas():
			var enemy := area.get_parent()
			if not strike_targets.has(enemy) and enemy.hit(facing):
				strike_targets[enemy] = true
				lume = mini(lume + 1, 4)
				vitals.emit(health, maximum, lume)

	var healing := Input.is_action_pressed(&"heal") and is_on_floor() and absf(axis) < 0.07 		and absf(velocity.x) < 10 and health < maximum and lume >= 2 		and not attack_clock.is_playing() and stun <= 0.0 and dash_time <= 0.0
	heal_time = heal_time + dt if healing else 0.0
	if heal_time >= 0.70:
		lume -= 2
		health += 1
		heal_time = 0.0
		vitals.emit(health, maximum, lume)
	if stun > 0.0:
		play_visual(&"hurt")
	elif dash_time > 0.0:
		play_visual(&"dash")
	elif attack_clock.is_playing():
		pass
	elif healing:
		play_visual(&"heal")
	elif not is_on_floor():
		play_visual(&"rise" if velocity.y < -170.0 else &"fall")
	elif land_pose > 0.0:
		play_visual(&"land")
	elif absf(velocity.x) > 25.0:
		play_visual(&"run" if absf(velocity.x) > 430.0 else &"walk")
		art.speed_scale = clampf(absf(velocity.x) / SPEED, 0.4, 1.1)
	else:
		play_visual(&"idle")

func face_direction(direction: int) -> void:
	facing = direction
	art.flip_h = direction < 0
	sword.position.x = 139.0 * direction

func play_visual(state: StringName, restart := false) -> void:
	if art.animation != state or restart:
		art.speed_scale = 1.0
		art.play(state)
		if restart:
			art.set_frame_and_progress(0,0.0)

func enable_strike() -> void:
	attack_active = true

func disable_strike() -> void:
	attack_active = false

func stop_attack() -> void:
	attack_clock.stop()
	disable_strike()

func hurt(direction: int) -> void:
	if immune > 0.0 or inputs_locked or health <= 0:
		return
	health -= 1
	vitals.emit(health, maximum, lume)
	stop_attack()
	stun = 0.215
	immune = 0.69
	heal_time = 0.0
	dash_time = 0.0
	velocity = Vector2(610 * direction, -340)
	if health == 0:
		play_visual(&"death", true)
		fell.emit()

func restore(spawn: Vector2) -> void:
	position = spawn
	velocity = Vector2.ZERO
	health = maximum
	lume = 2
	stun = 0
	immune = 0
	dash_time = 0
	dash_used = false
	dash_cooldown = 0
	coyote = 0
	jump_buffer = 0
	heal_time = 0
	art.modulate.a = 1.0
	stop_attack()
	play_visual(&"idle")
	vitals.emit(health, maximum, lume)
