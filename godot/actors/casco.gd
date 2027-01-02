extends CharacterBody2D

enum State { IDLE, WALK, WINDUP, ATTACK, RECOVER, HURT, DEATH }

@onready var art: AnimatedSprite2D = $Art
@onready var strike: Area2D = $Strike
@onready var edge: RayCast2D = $Edge

var player: CharacterBody2D
var state := State.IDLE
var time := 0.0
var health := 4
var facing := -1
var home := Vector2.ZERO
var hit_sent := false
var awake := false

func _ready() -> void:
	home = position
	turn(-1)

func _physics_process(dt: float) -> void:
	if not is_instance_valid(player):
		return
	velocity.y = minf(velocity.y + 1680.0 * dt, 1300.0)
	awake = global_position.distance_squared_to(player.global_position) < 1400.0*1400.0
	if not awake and state in [State.IDLE,State.WALK]:
		velocity.x = 0
		move_and_slide()
		return
	time += dt
	var dx := player.position.x - position.x
	var can_see: bool = absf(dx) < 660 and absf(player.position.y-position.y) < 215 and player.health > 0
	var walk := 0.0
	match state:
		State.IDLE:
			if can_see or time > 0.55:
				enter(State.WALK)
		State.WALK:
			if can_see and absf(position.x-home.x) < 440:
				turn(1 if dx > 0 else -1)
				if absf(dx) < 198:
					enter(State.WINDUP)
				else:
					walk = 235.0 * facing
			else:
				if absf(position.x-home.x) > 146 and (position.x-home.x)*facing > 0:
					turn(-facing)
				walk = 115.0 * facing
		State.WINDUP:
			if time >= 0.4167:
				enter(State.ATTACK)
		State.ATTACK:
			if not hit_sent:
				for area in strike.get_overlapping_areas():
					if area.get_parent() == player:
						player.hurt(facing)
						hit_sent = true
			if time >= 0.117:
				enter(State.RECOVER)
		State.RECOVER:
			if time >= 0.41:
				enter(State.IDLE)
		State.HURT:
			walk = move_toward(velocity.x,0.0,1700.0*dt)
			if time >= 0.20:
				enter(State.RECOVER)
		State.DEATH:
			walk = move_toward(velocity.x,0.0,1700.0*dt)
	if walk != 0.0 and is_on_floor():
		edge.position.x = 62 * signf(walk)
		edge.force_raycast_update()
		if not edge.is_colliding():
			walk = 0.0
			if state == State.WALK and not can_see:
				turn(-facing)
	velocity.x = walk
	move_and_slide()

func turn(direction: int) -> void:
	facing = direction
	art.flip_h = facing < 0
	strike.position.x = 117 * facing

func enter(next: State) -> void:
	state = next
	time = 0
	hit_sent = false
	var poses := [&"idle",&"walk",&"windup",&"attack",&"recover",&"hurt",&"death"]
	art.play(poses[int(next)])

func hit(direction: int) -> bool:
	if state == State.DEATH or (state == State.HURT and time < 0.09):
		return false
	health -= 1
	velocity.x = 175 * direction
	enter(State.DEATH if health == 0 else State.HURT)
	return true

func reset() -> void:
	position = home
	velocity = Vector2.ZERO
	health = 4
	enter(State.IDLE)
	turn(-1)
