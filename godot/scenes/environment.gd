extends RefCounted

const DROP := preload("res://art/environment/particulas_lume_00.png")

static func build(room: Node2D) -> void:
	var decor: Node2D = room.get_node("Props")
	var sun := Gradient.new()
	sun.colors = PackedColorArray([Color(1,1,1,0.92),Color(0.65,0.81,1,0.40),Color(0.25,0.49,0.68,0)])
	sun.offsets = PackedFloat32Array([0.0,0.45,1.0])
	var mask := GradientTexture2D.new()
	mask.gradient = sun
	mask.width = 128
	mask.height = 128
	mask.fill = GradientTexture2D.FILL_RADIAL
	mask.fill_from = Vector2(0.5,0.5)
	mask.fill_to = Vector2(1.0,0.5)
	light(decor,mask,Vector2(626,1332),Color(1.0,0.74,0.48),0.56,4.8,true)
	light(decor,mask,Vector2(1900,1150),Color(0.50,0.76,1.0),0.40,6.3,false)
	light(decor,mask,Vector2(3120,1143),Color(0.69,0.86,1.0),0.30,5.7,false)
	for waterfall in [Vector4(1930,928,1344,152),Vector4(3130,736,1664,124)]:
		var pixels := AnimatedSprite2D.new()
		var sets := SpriteFrames.new()
		sets.set_animation_speed(&"default", 9)
		for i in range(4):
			sets.add_frame(&"default",load("res://art/environment/agua_cascata_%02d.png" % i))
		pixels.sprite_frames = sets
		pixels.position = Vector2(waterfall.x,(waterfall.y + waterfall.z)*0.5)
		var sample := sets.get_frame_texture(&"default",0)
		pixels.scale = Vector2(waterfall.w/sample.get_width(),(waterfall.z-waterfall.y)/sample.get_height())
		pixels.modulate.a = 0.77
		decor.add_child(pixels)
		pixels.play()
		particles(decor,Vector2(waterfall.x,waterfall.z-18),14,true)
	particles(decor,Vector2(830,1220),18,false)
	particles(decor,Vector2(2750,1900),15,false)
	for n in ["vegetacao_samambaia_00386","vegetacao_grama_00842"]:
		var plant := decor.get_node_or_null(n) as Sprite2D
		if plant:
			var rest := plant.skew
			var breeze := plant.create_tween().set_loops().set_trans(Tween.TRANS_SINE).set_ease(Tween.EASE_IN_OUT)
			breeze.tween_property(plant,"skew",rest+.024,1.7)
			breeze.tween_property(plant,"skew",rest-.019,2.4)

static func light(parent: Node2D, texture: Texture2D, at: Vector2, color: Color, energy: float, size: float, shadow: bool) -> void:
	var lamp := PointLight2D.new()
	lamp.texture = texture
	lamp.color = color
	lamp.energy = energy
	lamp.position = at
	lamp.texture_scale = size
	lamp.shadow_enabled = shadow
	lamp.shadow_filter = Light2D.SHADOW_FILTER_PCF5
	parent.add_child(lamp)

static func particles(parent: Node2D, at: Vector2, count: int, splash: bool) -> void:
	var emitter := CPUParticles2D.new()
	emitter.position = at
	emitter.texture = DROP
	emitter.amount = count
	emitter.lifetime = 1.1 if splash else 4.3
	emitter.preprocess = emitter.lifetime
	emitter.emission_shape = CPUParticles2D.EMISSION_SHAPE_RECTANGLE
	emitter.emission_rect_extents = Vector2(49,11) if splash else Vector2(230,110)
	emitter.direction = Vector2.UP if splash else Vector2(0.8,-0.20)
	emitter.spread = 45
	emitter.gravity = Vector2(0,115) if splash else Vector2(0,-3)
	emitter.initial_velocity_min = 31 if splash else 6
	emitter.initial_velocity_max = 92 if splash else 20
	emitter.scale_amount_min = 0.12
	emitter.scale_amount_max = 0.3
	var fade := Gradient.new()
	fade.colors = PackedColorArray([Color(0.66,0.85,1,0),Color(0.83,0.9,1,0.47),Color(0.54,0.68,0.84,0)])
	fade.offsets = PackedFloat32Array([0,0.3,1])
	emitter.color_ramp = fade
	parent.add_child(emitter)
