extends Node

# SDL2 attack.h, expressed as 120 Hz simulation ticks.
enum Style { STAND, MOVING, AIR, UP, DOWN, LOW, RETURN, FINISH, AIR_RETURN, CHARGED, COUNTER }
enum { FIRST, LAST, CHAIN, LENGTH, STOP, CANCEL }
const CLIPS := [&"stand", &"moving", &"air", &"up", &"down", &"low", &"return", &"finish",
	&"air_return", &"charged", &"counter"]
const TIMING := [
	[5,17,26,37,100,20], [5,17,26,36,100,20], [5,17,24,35,112,19],
	[5,17,28,37,130,20], [5,17,29,38,155,22], [5,17,28,37,100,20],
	[6,17,24,34,111,21], [9,21,35,46,142,27], [6,17,26,36,123,21],
	[10,26,39,51,173,32], [5,18,29,40,157,22],
]
# Font/paint scale is independent of the world-space hit volumes.
const BOXES := [
	Rect2(50,-193,182,120), Rect2(47,-193,202,124), Rect2(48,-197,186,139),
	Rect2(-39,-369,191,214), Rect2(-77,-85,224,216), Rect2(37,-140,206,118),
	Rect2(48,-202,207,133), Rect2(41,-209,253,170), Rect2(31,-214,228,163),
	Rect2(37,-205,305,158), Rect2(34,-210,237,176)
]
const BUFFER := 17
const EARLY_EVADE := 3
const LAST_EVADE := 13
const SLASH := preload("res://art/hero_fx/slash_light.png")
const RISE := preload("res://art/hero_fx/slash_crescent.png")
const HEAVY := preload("res://art/hero_fx/slash_heavy.png")
const SPARK := preload("res://art/hero_fx/hit_spark.png")
const PARRY := preload("res://art/hero_fx/parry_ring.png")
const DASH := preload("res://art/hero_fx/dash_distortion.png")
const DODGE := preload("res://art/hero_fx/dodge_twist.png")
const HEAL := preload("res://art/hero_fx/lume_flare.png")

const VOICES := {
	&"slash_light": preload("res://art/hero_sfx/slash_light.wav"),
	&"slash_heavy": preload("res://art/hero_sfx/slash_heavy.wav"),
	&"slash_up": preload("res://art/hero_sfx/slash_up.wav"),
	&"slash_down": preload("res://art/hero_sfx/slash_down.wav"),
	&"slash_charged": preload("res://art/hero_sfx/slash_charged.wav"),
	&"hit_wood": preload("res://art/hero_sfx/hit_wood.wav"),
	&"hit_armor": preload("res://art/hero_sfx/hit_armor.wav"),
	&"dash": preload("res://art/hero_sfx/dash.wav"),
	&"dodge": preload("res://art/hero_sfx/dodge.wav"),
	&"dodge_perfect": preload("res://art/hero_sfx/dodge_perfect.wav"),
	&"magic_release": preload("res://art/hero_sfx/magic_release.wav"),
	&"player_damage": preload("res://art/hero_sfx/player_damage.wav"),
}

@onready var body = get_parent()
@onready var clock: AnimationPlayer = $"../AttackClock"

var style := -1
var tick := 0
var face := 1
var freeze := 0
var buffer := 0
var wish := 0
var wish_face := 1
var pending_charge := false
var charge := 0
var charging := false
var ground_chain := 0
var chain_left := 0
var air_chain := 0
var evade := 0
var evade_wait := 0
var evade_buffer := 0
var riposte := 0
var contacted: Array[Node] = []
var query := PhysicsShapeQueryParameters2D.new()
var box := RectangleShape2D.new()
var visuals: Array[Sprite2D] = []
var voices: Array[AudioStreamPlayer2D] = []
var fx_life := PackedInt32Array([0,0,0])

func _ready() -> void:
	query.shape = box
	query.collision_mask = 8
	query.collide_with_areas = true
	query.collide_with_bodies = false
	clock.callback_mode_process = AnimationMixer.ANIMATION_CALLBACK_MODE_PROCESS_MANUAL
	clock.callback_mode_method = AnimationMixer.ANIMATION_CALLBACK_MODE_METHOD_IMMEDIATE
	var clips := AnimationLibrary.new()
	for id in CLIPS.size():
		var timing: Array = TIMING[id]
		var clip := Animation.new()
		clip.length = float(timing[LENGTH])/120.0
		var poses := clip.add_track(Animation.TYPE_METHOD)
		clip.track_set_path(poses, NodePath("Combat"))
		for stamp in [[0,0],[timing[FIRST],1],[timing[LAST]-2,2],[timing[LAST]+1,3]]:
			clip.track_insert_key(poses,float(stamp[0])/120.0,{"method": &"pose", "args": [stamp[1]]})
		clips.add_animation(CLIPS[id],clip)
	clock.add_animation_library(&"",clips)
	for i in 3:
		var sprite := Sprite2D.new()
		sprite.top_level = true
		sprite.z_index = 2
		sprite.hide()
		add_child(sprite)
		visuals.append(sprite)
		var voice := AudioStreamPlayer2D.new()
		voice.volume_db = -10.0
		voice.max_distance = 1400.0
		add_child(voice)
		voices.append(voice)

func sound(channel: int, cue: StringName) -> void:
	var voice := voices[channel]
	voice.stream = VOICES[cue]
	voice.play()

func capture(axis: float, grounded: bool) -> void:
	if Input.is_action_just_pressed(&"attack"):
		wish = int(Input.is_action_pressed(&"down")) - int(Input.is_action_pressed(&"up")) if body.has_vertical else 0
		wish_face = int(signf(axis)) if absf(axis) > 0.3 else body.facing
		pending_charge = false
		buffer = BUFFER
		charging = body.has_vertical and grounded and wish == 0 and not busy_for_charge()
		charge = 0
	if body.has_dash and Input.is_action_just_pressed(&"evade"):
		evade_buffer = BUFFER

func busy_for_charge() -> bool:
	return evade > 0 or body.dash_time > 0.0 or body.stun > 0.0 or body.rope.attached()

func begin_tick(grounded: bool, axis: float) -> void:
	evade_wait = maxi(0,evade_wait-1)
	riposte = maxi(0,riposte-1)
	chain_left = maxi(0,chain_left-1)
	if not grounded or chain_left == 0:
		ground_chain = 0
	if grounded:
		air_chain = 0
	if charging:
		if not grounded or busy_for_charge() or Input.is_action_pressed(&"jump") or Input.is_action_pressed(&"heal"):
			charging = false
			charge = 0
		elif not Input.is_action_pressed(&"attack"):
			if charge >= 61:
				wish = 0
				pending_charge = true
				buffer = BUFFER
			charging = false
			charge = 0
		else:
			charge = mini(61,charge+1)
	if evade > 0:
		evade = evade+1 if evade < 23 else 0
	if evade_buffer > 0 and evade_wait == 0 and grounded and body.dash_time <= 0.0 and body.stun <= 0.0 and can_cancel() and not body.rope.busy():
		clear()
		body.face_direction(int(signf(axis)) if absf(axis) > 0.3 else body.facing)
		evade = 1
		evade_wait = 39
		sound(2,&"dodge")
		burst(2,DODGE,body.global_position+Vector2(0,-75),170.0,0.0,18)
	evade_buffer = maxi(0,evade_buffer-1)

func can_cancel() -> bool:
	return style == -1 or tick >= TIMING[style][CANCEL]

func dodge_speed() -> float:
	return body.facing * lerpf(880.0,420.0,smoothstep(2.0,16.0,float(evade)))

func evade_hit() -> bool:
	if evade < EARLY_EVADE or evade > LAST_EVADE:
		return false
	if evade <= 6 and riposte == 0:
		riposte = 38
		sound(1,&"dodge_perfect")
		burst(1,PARRY,body.global_position+Vector2(0,-138),175.0,0.0,14)
	return true

func after_motion(grounded: bool, axis: float) -> void:
	if style >= 0:
		tick += 1
		clock.advance(1.0/120.0)
		var timing: Array = TIMING[style]
		if tick == timing[FIRST]:
			var cue := &"slash_light"
			match style:
				Style.UP: cue = &"slash_up"
				Style.DOWN: cue = &"slash_down"
				Style.CHARGED: cue = &"slash_charged"
				Style.FINISH, Style.COUNTER: cue = &"slash_heavy"
			sound(0,cue)
			var tex := RISE if style == Style.UP or style == Style.DOWN else (HEAVY if timing[STOP] >= 140 else SLASH)
			var at: Vector2 = body.global_position + Vector2(BOXES[style].get_center().x*face,BOXES[style].get_center().y)
			burst(0,tex,at,BOXES[style].size.length()*1.11,-PI*0.45*face if style == Style.UP else (PI*0.45*face if style == Style.DOWN else 0.0),13)
		if tick >= timing[FIRST] and tick <= timing[LAST]:
			find_contacts()
		if tick >= timing[LENGTH]:
			end_cut()
	if buffer == 0:
		return
	var can_chain: bool = style == -1 or tick >= TIMING[style][CHAIN]
	var counter := grounded and wish == 0 and riposte > 0 and not pending_charge
	var aerial_limit := not grounded and wish == 0 and air_chain >= (2 if body.has_dash else 1)
	if freeze == 0 and can_chain and (evade == 0 or (counter and evade > LAST_EVADE)) and not aerial_limit and body.stun <= 0.0 and body.dash_time <= 0.0 and not body.rope.busy():
		var next := Style.STAND
		if counter:
			next = Style.COUNTER
			evade = 0
			riposte = 0
		elif wish < 0:
			next = Style.UP
		elif wish > 0:
			next = Style.LOW if grounded else Style.DOWN
		elif not grounded:
			next = Style.AIR if air_chain == 0 else Style.AIR_RETURN
			air_chain += 1
		elif pending_charge:
			next = Style.CHARGED
		elif body.has_vertical and ground_chain == 1:
			next = Style.RETURN
		elif body.has_vertical and ground_chain == 2:
			next = Style.FINISH
		elif absf(body.velocity.x) >= 170.0 or absf(axis) >= 0.42:
			next = Style.MOVING
		ground_chain = ground_chain+1 if body.has_vertical and grounded and next in [Style.STAND,Style.MOVING,Style.RETURN] else 0
		chain_left = TIMING[next][LENGTH]+12
		start(next)
	else:
		buffer -= 1

func start(next: int) -> void:
	style = next
	tick = 0
	face = wish_face
	buffer = 0
	pending_charge = false
	contacted.clear()
	body.face_direction(face)
	body.play_visual(CLIPS[style],true)
	body.art.pause()
	clock.stop()
	clock.play(CLIPS[style])
	clock.advance(0.0)

func pose(index: int) -> void:
	if style >= 0:
		body.art.frame = index

func find_contacts() -> void:
	var rect: Rect2 = BOXES[style]
	box.size = rect.size
	var at: Vector2 = body.global_position+rect.get_center()*Vector2(face,1)
	query.transform = Transform2D(0.0,at)
	for result in body.get_world_2d().direct_space_state.intersect_shape(query,12):
		var target: Node = result.collider.get_parent()
		if contacted.has(target) or not target.has_method(&"hit") or not target.hit(face):
			continue
		contacted.append(target)
		body.add_lume(1)
		freeze = maxi(freeze,roundi(6.0*TIMING[style][STOP]/100.0))
		var impact: Vector2 = result.collider.global_position.lerp(at,0.40)
		sound(1,&"hit_wood" if target.is_in_group(&"training_dummy") else &"hit_armor")
		burst(1,SPARK,impact,162.0,0.22*face,15)
		if style == Style.DOWN and body.has_pogo and body.has_vertical and not body.is_on_floor() \
			and body.velocity.y >= 0.0 and impact.y >= body.global_position.y-35.0:
			body.pogo()
			end_cut()
			return

func end_cut() -> void:
	clock.stop()
	style = -1
	tick = 0
	contacted.clear()

func clear() -> void:
	end_cut()
	buffer = 0
	charge = 0
	charging = false
	pending_charge = false
	riposte = 0
	evade = 0
	evade_buffer = 0
	ground_chain = 0
	chain_left = 0

func burst(channel: int, tex: Texture2D, at: Vector2, width: float, angle: float, life: int) -> void:
	var sprite := visuals[channel]
	sprite.texture = tex
	sprite.global_position = at
	sprite.scale = Vector2.ONE * width / tex.get_width()
	sprite.flip_h = body.facing < 0
	sprite.rotation = angle
	sprite.modulate.a = 0.78
	sprite.show()
	fx_life[channel] = life

func fade_fx() -> void:
	for i in 3:
		if fx_life[i] > 0:
			fx_life[i] -= 1
			visuals[i].modulate.a = minf(0.78,fx_life[i]*0.095)
			visuals[i].visible = fx_life[i] > 0
