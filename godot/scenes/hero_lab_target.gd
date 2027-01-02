extends Node2D

@onready var art: Sprite2D = $Art
var count := 0
var home := Vector2.ZERO
var spawn := Vector2.ZERO
var impulse := 0.0

func _ready() -> void:
	add_to_group(&"training_dummy")
	home = art.position
	spawn = position

func hit(direction: int) -> bool:
	count += 1
	impulse = 1260.0*direction
	art.modulate = Color(1.36,1.16,0.88)
	return true

func _physics_process(dt: float) -> void:
	art.position.x = move_toward(art.position.x,home.x,170.0*dt)+impulse*dt
	impulse = move_toward(impulse,0.0,9400.0*dt)
	art.modulate = art.modulate.lerp(Color.WHITE,0.13)

func rope_pull(to: Vector2, dt: float) -> void:
	if global_position.distance_to(to) > 190.0:
		global_position = global_position.move_toward(to,720.0*dt)

func reset() -> void:
	position = spawn
	count = 0
	impulse = 0.0
	art.position = home
	art.modulate = Color.WHITE
