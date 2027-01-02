extends CharacterBody2D

signal vitals(health: int, maximum: int, lume: int)
signal fell

const SPEED := 600.0
const JUMP := -1250.0
const UP_GRAVITY := 2600.0
const DOWN_GRAVITY := 3030.0
const CORNER_LIMIT := 22
const HEAL_COST := 2
const HEAL_TIME := 0.70

@onready var art: AnimatedSprite2D = $Art
@onready var combat = $Combat
@onready var rope = $Rope
@onready var camera: Camera2D = $Camera2D

var health := 5
var maximum := 5
var lume := 2
var capacity := 4
var has_dash := false
var has_wall := false
var has_vertical := false
var has_pogo := false
var has_rope := false
var has_double_dash := false
var inputs_locked := true
var facing := 1
var coyote := 0.0
var jump_buffer := 0.0
var dash_buffer := 0.0
var dash_time := 0.0
var dash_cooldown := 0.0
var dash_speed := 0.0
var air_dashes := 0
var wall_grace := 0.0
var wall_side := 0
var wall_jump_time := 0.0
var wall_sliding := false
var immune := 0.0
var stun := 0.0
var land_pose := 0.0
var brake_pose := 0.0
var pogo_pose := 0.0
var heal_time := 0.0
var heal_ready := true
var corner_corrections := 0
var grounded := false

func _physics_process(dt: float) -> void:
	if inputs_locked or health <= 0:
		return
	var axis := Input.get_axis(&"left",&"right")
	var vertical := float(int(Input.is_action_pressed(&"down"))-int(Input.is_action_pressed(&"up")))
	grounded = is_on_floor() and rope.phase != rope.SWING
	var jump_tap := Input.is_action_just_pressed(&"jump")
	if jump_tap:
		jump_buffer = 14.0/120.0
	if has_dash and Input.is_action_just_pressed(&"dash"):
		dash_buffer = 17.0/120.0
	combat.capture(axis,grounded)
	if combat.freeze > 0:
		combat.freeze -= 1
		camera.offset = Vector2((-1.0 if combat.freeze%2 == 0 else 1.0)*minf(combat.freeze*1.5,8.0),0)
		return
	camera.offset = camera.offset.move_toward(Vector2.ZERO,2.4)
	combat.fade_fx()
	timers(dt)
	combat.begin_tick(grounded,axis)
	rope.prepare(axis,vertical,Input.is_action_just_pressed(&"rope"),
		jump_tap or dash_buffer > 0.0 or combat.buffer > 0,combat.style < 0 and combat.evade == 0 and dash_time <= 0.0)

	var side := wall_at(axis)
	if grounded:
		coyote = 0.10
		air_dashes = 0
		wall_grace = 0.0
	elif side != 0 and wall_jump_time <= 0.0:
		wall_side = side
		wall_grace = 8.0/120.0
	var was_sliding := wall_sliding
	wall_sliding = side != 0 and not grounded and not rope.attached() and stun <= 0.0 and wall_jump_time <= 0.0 and velocity.y >= 0.0

	# Preserve queued jumps during hit pause and the locked portion of a dodge.
	if stun <= 0.0 and (combat.evade == 0 or combat.evade >= 16) and not rope.attached():
		if not launch_if_ready():
			begin_dash(axis,side)
	if stun <= 0.0 and dash_time <= 0.0 and combat.style < 0 and combat.evade == 0 and wall_jump_time <= 0.15 and absf(axis) > 0.12:
		face_direction(int(signf(axis)))
	var before_x := velocity.x
	drive(dt,axis)
	if velocity.y < 0.0 and dash_time <= 0.0:
		correct_corner(dt,axis)
	move_and_slide()
	if dash_time > 0.0 and is_on_wall():
		dash_time = 0.0
	if not grounded and is_on_floor() and not rope.attached():
		land_pose = 0.11
		brake_pose = 0.0
	elif grounded and absf(before_x) > 300.0 and absf(axis) < 0.07 and brake_pose <= 0.0:
		brake_pose = 0.10
		play_visual(&"brake",true)
	rope.step(dt,vertical)
	combat.after_motion(is_on_floor() and not rope.attached(),axis)
	update_heal(dt,axis,was_sliding or wall_sliding)
	update_pose()

func timers(dt: float) -> void:
	jump_buffer = maxf(0.0,jump_buffer-dt)
	dash_buffer = maxf(0.0,dash_buffer-dt)
	coyote = maxf(0.0,coyote-dt)
	wall_grace = maxf(0.0,wall_grace-dt)
	wall_jump_time = maxf(0.0,wall_jump_time-dt)
	stun = maxf(0.0,stun-dt)
	immune = maxf(0.0,immune-dt)
	land_pose = maxf(0.0,land_pose-dt)
	brake_pose = maxf(0.0,brake_pose-dt)
	pogo_pose = maxf(0.0,pogo_pose-dt)
	dash_cooldown = maxf(0.0,dash_cooldown-dt)
	if dash_time > 0.0:
		dash_time = maxf(0.0,dash_time-dt)
		if dash_time == 0.0:
			velocity.x = facing*480.0

func wall_at(axis: float) -> int:
	if (not has_wall and dash_buffer <= 0.0) or absf(axis) < 0.15 or grounded:
		return 0
	var side := int(signf(axis))
	return side if test_move(global_transform,Vector2(side*8,0)) else 0

func launch_if_ready() -> bool:
	if jump_buffer <= 0.0 or (not grounded and coyote <= 0.0 and wall_grace <= 0.0):
		return false
	if not grounded and coyote <= 0.0 and wall_grace > 0.0 and has_wall:
		wall_jump_time = 32.0/120.0
		velocity = Vector2(-wall_side*710.0,-1120.0)
		face_direction(-wall_side)
		play_visual(&"wall_jump",true)
	else:
		velocity.y = JUMP
		if combat.style < 0:
			play_visual(&"rise",true)
	grounded = false
	coyote = 0.0
	jump_buffer = 0.0
	wall_grace = 0.0
	wall_sliding = false
	dash_time = 0.0
	land_pose = 0.0
	return true

func begin_dash(axis: float, side: int) -> void:
	if not has_dash or dash_buffer <= 0.0 or dash_cooldown > 0.0 or combat.evade > 0 or not combat.can_cancel():
		return
	var direction := int(signf(axis)) if absf(axis) > 0.15 else facing
	if side == direction or (not grounded and air_dashes >= (2 if has_double_dash else 1)):
		return
	face_direction(direction)
	if not grounded:
		air_dashes += 1
	combat.clear()
	dash_buffer = 0.0
	wall_jump_time = 0.0
	wall_sliding = false
	dash_time = 20.0/120.0
	dash_cooldown = 39.0/120.0
	dash_speed = 1800.0 if grounded else 1650.0
	combat.sound(2,&"dash")
	combat.burst(2,combat.DASH,global_position+Vector2(-46*facing,-118),227.0,0.0,17)

func drive(dt: float, axis: float) -> void:
	if dash_time > 0.0:
		var u := 1.0-dash_time*6.0
		velocity = Vector2(facing*dash_speed*(1.16-0.67*smoothstep(0.45,1.0,u)),0)
		return
	var grav := (2650.0 if stun > 0.0 or wall_jump_time > 0.0 else (UP_GRAVITY if velocity.y < 0.0 else DOWN_GRAVITY))
	velocity.y = minf(velocity.y+grav*dt,1580.0)
	if wall_sliding:
		velocity.y = minf(velocity.y,185.0)
	if velocity.y < -565.0 and not Input.is_action_pressed(&"jump") and wall_jump_time <= 0.0 and not rope.attached() and stun <= 0.0 and pogo_pose <= 0.0:
		velocity.y = -565.0
	if stun > 0.0:
		velocity.x = move_toward(velocity.x,0.0,1850.0*dt)
	elif combat.evade > 0 and combat.evade < 16:
		velocity.x = combat.dodge_speed()
	elif rope.phase == rope.SWING:
		velocity.x = clampf(velocity.x+axis*1620.0*dt,-1440.0,1440.0)
	elif wall_jump_time <= 18.0/120.0:
		var aim := axis*SPEED
		var accel := 7800.0 if grounded else 7600.0
		if absf(axis) < 0.07:
			accel = 9200.0 if grounded else 4800.0
		elif aim*velocity.x < 0.0:
			accel = 12000.0 if grounded else 10000.0
		velocity.x = move_toward(velocity.x,aim,accel*dt)

func correct_corner(dt: float, axis: float) -> void:
	if stun > 0.0 or wall_jump_time > 0.0 or rope.attached():
		return
	var advance := Vector2(velocity.x,velocity.y)*dt
	if not test_move(global_transform,Vector2(0,advance.y)):
		return
	var first := -1 if axis < -0.15 else 1
	for direction in [first,-first]:
		for n in [4,8,12,16,20,CORNER_LIMIT]:
			var shift := Vector2(direction*n,0)
			if test_move(global_transform,shift):
				break
			if not test_move(global_transform.translated(shift),advance):
				move_and_collide(shift)
				corner_corrections += 1
				return

func pogo() -> void:
	velocity.y = -570.0
	pogo_pose = 0.14
	air_dashes = 0
	combat.air_chain = 0
	play_visual(&"pogo",true)

func update_heal(dt: float, axis: float, on_wall: bool) -> void:
	if not Input.is_action_pressed(&"heal"):
		heal_ready = true
		heal_time = 0.0
		return
	var valid: bool = health < maximum and lume >= HEAL_COST and is_on_floor() and not on_wall 		and absf(axis) < 0.07 and absf(velocity.x) < 10.0 and combat.style < 0 and combat.evade == 0 		and stun <= 0.0 and dash_time <= 0.0 and not rope.busy() and not Input.is_action_pressed(&"jump")
	if not valid or not heal_ready:
		heal_time = 0.0
		heal_ready = false
		return
	heal_time += dt
	if heal_time >= HEAL_TIME:
		heal_ready = false
		heal_time = 0.0
		health += 1
		add_lume(-HEAL_COST)
		combat.sound(1,&"magic_release")
		combat.burst(1,combat.HEAL,global_position+Vector2(0,-131),157.0,0.0,24)

func update_pose() -> void:
	art.modulate.a = 0.64 if immune > 0.0 and int(immune*16.0)%2 == 1 else 1.0
	if stun > 0.0:
		play_visual(&"hurt")
	elif dash_time > 0.0:
		play_visual(&"dash")
	elif combat.evade > 0:
		play_visual(&"dodge")
	elif combat.style >= 0:
		return
	elif heal_time > 0.0:
		play_visual(&"heal")
	elif combat.charge >= 27:
		play_visual(&"charge")
	elif wall_sliding:
		play_visual(&"wall")
	elif wall_jump_time > 0.05:
		play_visual(&"wall_jump")
	elif pogo_pose > 0.0:
		play_visual(&"pogo")
	elif not is_on_floor():
		play_visual(&"rise" if velocity.y < -170.0 else &"fall")
	elif land_pose > 0.0:
		play_visual(&"land")
	elif brake_pose > 0.0:
		play_visual(&"brake")
	elif absf(velocity.x) > 25.0:
		play_visual(&"run" if absf(velocity.x) > 430.0 else &"walk")
		art.speed_scale = clampf(absf(velocity.x)/SPEED,0.4,1.1)
	else:
		play_visual(&"idle")

func add_lume(amount: int) -> void:
	lume = clampi(lume+amount,0,capacity)
	vitals.emit(health,maximum,lume)

func face_direction(direction: int) -> void:
	facing = direction
	art.flip_h = direction < 0

func play_visual(state: StringName,restart := false) -> void:
	if art.animation != state or restart:
		art.speed_scale = 1.0
		art.play(state)
		if restart:
			art.set_frame_and_progress(0,0.0)

func stop_attack() -> void:
	combat.clear()

func hurt(direction: int) -> bool:
	if immune > 0.0 or inputs_locked or health <= 0 or combat.evade_hit():
		return false
	health -= 1
	vitals.emit(health,maximum,lume)
	stop_attack()
	stun = 0.215
	immune = 0.69
	heal_time = 0.0
	heal_ready = false
	dash_time = 0.0
	rope.reset()
	velocity = Vector2(650*direction,-340)
	camera.offset = Vector2(7*direction,-4)
	combat.sound(1,&"player_damage")
	combat.burst(1,combat.SPARK,global_position+Vector2(0,-139),154.0,0.0,13)
	if health == 0:
		play_visual(&"death",true)
		fell.emit()
	return true

func restore(spawn: Vector2) -> void:
	position = spawn
	velocity = Vector2.ZERO
	health = maximum
	lume = 2
	stun = 0.0
	immune = 0.0
	dash_time = 0.0
	dash_buffer = 0.0
	air_dashes = 0
	dash_cooldown = 0.0
	coyote = 0.0
	jump_buffer = 0.0
	wall_grace = 0.0
	wall_jump_time = 0.0
	wall_sliding = false
	land_pose = 0.0
	brake_pose = 0.0
	pogo_pose = 0.0
	heal_time = 0.0
	heal_ready = true
	combat.freeze = 0
	combat.air_chain = 0
	combat.evade_wait = 0
	combat.clear()
	rope.reset()
	art.modulate.a = 1.0
	camera.offset = Vector2.ZERO
	play_visual(&"idle")
	vitals.emit(health,maximum,lume)
