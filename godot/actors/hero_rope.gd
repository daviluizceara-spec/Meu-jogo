extends Node2D

signal latched(anchor: Node2D)
signal pulled(anchor: Node2D)

enum { FREE, CAST, SWING, PULL, RETRACT }
const REACH := 1100.0
const MIN_LENGTH := 100.0
const SHOULDER := Vector2(0,-180)
const CAST_TICKS := 19
const DRAW_POINTS := 17

const HEAD := preload("res://art/rope/cabeca.png")
const TORSO := preload("res://art/rope/torso.png")
const CLOAK := preload("res://art/rope/manto_cauda.png")
const PANEL := preload("res://art/rope/manto_painel.png")
const ARM := preload("res://art/rope/braco.png")
const FOREARM := preload("res://art/rope/antebraco.png")
const HAND := preload("res://art/rope/mao_fechada.png")
const OPEN_HAND := preload("res://art/rope/mao_aberta.png")
const THIGH := preload("res://art/rope/coxa.png")
const SHIN := preload("res://art/rope/canela.png")
const FOOT := preload("res://art/rope/bota.png")
const SHEATH := preload("res://art/rope/bainha.png")
const SEGMENT := preload("res://art/rope/corda_segmento.png")
const HOOK := preload("res://art/rope/gancho.png")

@onready var body = get_parent()
var pivots: Dictionary[Texture2D, Vector2] = {}
var phase := FREE
var age := 0
var anchor: Node2D
var end := Vector2.ZERO
var length := 0.0
var angular := 0.0
var cloth := 0.0
var drawing := false

func _ready() -> void:
	var keys: Dictionary = JSON.parse_string(FileAccess.get_file_as_string("res://art/rope/pivots.json"))
	for image: Texture2D in [HEAD,TORSO,CLOAK,PANEL,ARM,FOREARM,HAND,OPEN_HAND,THIGH,SHIN,FOOT,SHEATH,HOOK]:
		var pivot: Array = keys[image.resource_path.get_file().get_basename()]
		pivots[image] = Vector2(pivot[0],pivot[1])

func busy() -> bool:
	return phase == CAST or phase == SWING or phase == PULL

func attached() -> bool:
	return phase == SWING or phase == PULL

func shoulder() -> Vector2:
	return body.global_position+SHOULDER

func enter(next: int) -> void:
	phase = next
	age = 0

func reset() -> void:
	enter(FREE)
	anchor = null
	cloth = 0.0
	draw_line_state()

func blocked(origin: Vector2, destination: Vector2) -> Dictionary:
	var ray := PhysicsRayQueryParameters2D.create(origin,destination,1)
	return get_world_2d().direct_space_state.intersect_ray(ray)

func cast(axis: float, vertical: float) -> void:
	var from := shoulder()
	var aimed := absf(axis) > 0.22 or vertical != 0.0
	var direction := Vector2(axis,vertical).normalized() if aimed else Vector2(body.facing,-0.55).normalized()
	var score := INF
	anchor = null
	for candidate in get_tree().get_nodes_in_group(&"rope_anchor"):
		var delta: Vector2 = candidate.global_position-from
		var reach := 590.0 if candidate.has_method(&"rope_pull") else REACH
		var distance := delta.length()
		if distance < 88.0 or distance > reach:
			continue
		var alignment := delta.dot(direction)/distance
		if aimed and alignment < 0.48:
			continue
		var cost := distance+(1.0-alignment)*(925.0 if aimed else 365.0)
		if cost < score and blocked(from,candidate.global_position).is_empty():
			score = cost
			anchor = candidate
	if anchor != null:
		end = anchor.global_position
	else:
		end = from+direction*320.0
		var obstacle := blocked(from,end)
		if not obstacle.is_empty():
			end = obstacle.position-direction*2.0
	enter(CAST)

func prepare(axis: float, vertical: float, wants_rope: bool, release: bool, can_cast: bool) -> void:
	if not body.has_rope or body.stun > 0.0 or body.health == 0:
		if busy():
			enter(RETRACT)
		return
	if attached() and (wants_rope or release):
		enter(RETRACT)
	elif phase == FREE and wants_rope and can_cast:
		cast(axis,vertical)

func step(dt: float, vertical: float) -> void:
	if phase == FREE:
		return
	age += 1
	match phase:
		CAST:
			if is_instance_valid(anchor):
				end = anchor.global_position
			if age >= CAST_TICKS:
				if not is_instance_valid(anchor) or shoulder().distance_to(end)>REACH+48.0 or not blocked(shoulder(),end).is_empty():
					enter(RETRACT)
				else:
					length = clampf(shoulder().distance_to(end),MIN_LENGTH,REACH)
					if anchor.get_meta(&"pull",false) or anchor.has_method(&"rope_pull"):
						enter(PULL)
					else:
						enter(SWING)
						body.velocity.y = minf(body.velocity.y,-75.0)
					latched.emit(anchor)
		SWING:
			length = clampf(length+vertical*(480.0 if vertical>0.0 else 535.0)*dt,MIN_LENGTH,REACH)
			constrain(dt)
		PULL:
			if not is_instance_valid(anchor) or not blocked(shoulder(),anchor.global_position).is_empty():
				enter(RETRACT)
			else:
				end = anchor.global_position
				if age > 13 and age < 45 and anchor.has_method(&"rope_pull"):
					anchor.rope_pull(shoulder(),dt)
				if age >= 58:
					pulled.emit(anchor)
					enter(RETRACT)
		RETRACT:
			if age >= 22:
				enter(FREE)
	draw_line_state()

func constrain(dt: float) -> void:
	var radial := shoulder()-end
	var distance := radial.length()
	if distance < 0.01:
		return
	var normal := radial/distance
	var radial_speed: float = body.velocity.dot(normal)
	angular = body.velocity.cross(normal)/maxf(distance,100.0)
	if not blocked(shoulder(),end).is_empty():
		enter(RETRACT)
		return
	if distance > length:
		body.move_and_collide(-normal*(distance-length))
		# Preserve velocity along the arc and add the inward speed while reeling.
		var reel_speed := maxf(0.0,(distance-length)/dt) if Input.is_action_pressed(&"up") else 0.0
		body.velocity -= normal * maxf(0.0,radial_speed+minf(reel_speed,535.0))
		if shoulder().distance_to(end)>length+28.0:
			enter(RETRACT)

func draw_line_state() -> void:
	drawing = phase != FREE and body.health > 0 and body.stun <= 0.0
	body.art.visible = not drawing
	visible = drawing
	if drawing:
		var target := clampf(angular,-3.0,3.0)*-0.32
		cloth = lerpf(cloth,target,0.10)
		queue_redraw()

func stamp(texture: Texture2D, at: Vector2, rotation: float, size: float, face := 1, tone := Color.WHITE) -> void:
	draw_set_transform(at,rotation,Vector2(size*face,size))
	draw_texture(texture,-pivots[texture],tone)

func limb(upper: Texture2D, lower: Texture2D, first: Vector2, joint: Vector2, tip: Vector2, face: int, tone := Color.WHITE) -> void:
	stamp(upper, first, (joint-first).angle()-PI*0.5,0.56,face,tone)
	stamp(lower, joint, (tip-joint).angle()-PI*0.5,0.56,face,tone)

func _draw() -> void:
	if not drawing:
		return
	var tip := to_local(end)
	var face := 1 if tip.x >= 0.0 else -1
	var amount := smoothstep(0.0,CAST_TICKS,float(age)) if phase == CAST else (1.0-smoothstep(0.0,22.0,float(age)) if phase == RETRACT else 1.0)
	var arc := clampf(atan2(-tip.x*face,maxf(50.0,SHOULDER.y-tip.y)),-1.25,1.25)
	var lean := (arc*0.16+angular*0.06)*face*amount
	var hip := SHOULDER+Vector2.DOWN.rotated(lean)*52.0
	for rear in [true,false]:
		var tone := Color("#aca3ae") if rear else Color.WHITE
		var bend := ((-0.35 if rear else 0.38)+0.34*arc)*face*amount
		var knee := hip+Vector2.DOWN.rotated(bend)*45.0
		var foot := knee+Vector2.DOWN.rotated((0.42-0.19*arc)*face*amount)*41.0
		limb(THIGH,SHIN,hip+Vector2(-5.0*face if rear else 0.0,0),knee,foot,face,tone)
		stamp(FOOT,foot,lean,0.56,face,tone)
		if rear:
			var back := SHOULDER+Vector2(-7.0*face,3)
			var elbow := back+Vector2(-19.0*face,29)
			var hand := elbow+Vector2(8.0*face,33)
			limb(ARM,FOREARM,back,elbow,hand,face,tone)
			stamp(OPEN_HAND,hand,lean,0.56,face,tone)
			stamp(PANEL,SHOULDER+Vector2(-7.0*face,0),(cloth*0.44*face+lean)*amount,0.56,face)
			stamp(CLOAK,SHOULDER+Vector2(-6.0*face,10),(cloth*0.76*face+lean)*amount,0.56,face,Color("#e9dbe5"))
			stamp(SHEATH,hip+Vector2(-20.0*face,-8),lean-0.3*face,0.56,face)
	stamp(TORSO,SHOULDER,-lean,0.56,face)
	stamp(HEAD,SHOULDER+Vector2(5.0*face,0),-arc*0.09*face*amount,0.56,face)
	var front := SHOULDER+Vector2(10.0*face,5)
	var direction := front.direction_to(front.lerp(tip,amount)+Vector2(28.0*face,34)*(1.0-amount))
	var reach := clampf(front.distance_to(tip)*amount,38.0,72.0)
	var mid := (reach*reach+38.0*38.0-35.0*35.0)/(2.0*reach)
	var elbow := front+direction*mid+direction.orthogonal()*sqrt(maxf(0.0,38.0*38.0-mid*mid))*-face
	var grip := front+direction*reach
	limb(ARM,FOREARM,front,elbow,grip,face)
	stamp(HAND,grip,direction.angle()+PI*0.5,0.56,face)
	tip = grip.lerp(tip,amount)
	var last := grip
	var slack := 0.0 if attached() else 17.0
	for i in range(1,DRAW_POINTS):
		var t := float(i)/(DRAW_POINTS-1)
		var next := grip.lerp(tip,t)+Vector2.DOWN*(slack*4*t*(1-t))
		var segment := next-last
		if segment.length_squared()>1.0:
			draw_set_transform(last.lerp(next,0.5),segment.angle(),Vector2.ONE)
			var span := segment.length()+1.0
			draw_texture_rect(SEGMENT,Rect2(-span*0.5,-2.5,span,5.0),false)
		last = next
	stamp(HOOK,tip,grip.direction_to(tip).angle(),0.45,1)
	draw_set_transform(Vector2.ZERO)
