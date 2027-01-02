extends "res://tests/verify.gd"

func teleport(at: Vector2) -> void:
	player.face_direction(1)
	await super.teleport(at)

func wait_cut(at: int) -> void:
	for _i in 55:
		if player.combat.tick >= at:
			return
		await ticks(1)

func run() -> void:
	if not evidence.is_empty():
		DirAccess.make_dir_recursive_absolute(evidence)
	room.set_training(false)
	await ticks(10)
	await tap(KEY_K)
	await tap(KEY_L)
	await tap(KEY_F)
	check(player.dash_time == 0 and player.combat.evade == 0 and not player.rope.busy(),
		"perfil inicial bloqueia dash, esquiva e corda")
	key(KEY_W)
	await tap(KEY_J)
	key(KEY_W,false)
	check(player.combat.style == player.combat.Style.STAND,"corte vertical travado se resolve em corte básico")

	room.set_training(true)
	await ticks(10)
	var low := await jump_height(3)
	await teleport(room.SPAWN)
	var high := await jump_height(55)
	check(high > low+100.0,"salto variável %.0f / %.0f unidades" % [low,high])

	await teleport(Vector2(1458,1536))
	key(KEY_D)
	for _i in 40:
		if not player.is_on_floor():
			break
		await ticks(1)
	check(not player.is_on_floor() and player.coyote > 0.0,"perde contato mantendo coyote time")
	key(KEY_SPACE)
	await ticks(3)
	key(KEY_SPACE,false)
	key(KEY_D,false)
	check(player.velocity.y < -700.0,"salta após sair da borda")

	await teleport(Vector2(440,1490))
	player.velocity.y = 650
	key(KEY_SPACE)
	await ticks(16)
	key(KEY_SPACE,false)
	check(player.velocity.y < -700.0 and not player.is_on_floor(),"jump buffer consome salto ao aterrissar")

	await teleport(Vector2(1168,1536))
	var n: int = player.corner_corrections
	key(KEY_SPACE)
	await ticks(16)
	key(KEY_SPACE,false)
	check(player.corner_corrections > n and player.position.x < 1167.0 and player.velocity.y < 0.0,"correção de quina desloca lateralmente sem perder a subida")

	await teleport(Vector2(4050,1310))
	player.velocity.y = 380.0
	key(KEY_D)
	await ticks(12)
	check(player.wall_sliding and player.velocity.y <= 190.0,"deslize desacelera a queda")
	key(KEY_SPACE)
	await ticks(7)
	key(KEY_SPACE,false)
	key(KEY_D,false)
	check(player.velocity.x < -500.0 and player.velocity.y < -800.0,"salto de parede afasta o corpo")

	await teleport(room.SPAWN)
	await tap(KEY_K)
	check(player.dash_time > 0.0 and player.velocity.x > 1600.0,"dash terrestre com curva de velocidade")
	await teleport(Vector2(300,974))
	await tap(KEY_K)
	check(player.dash_time > 0.0 and player.air_dashes == 1,"dash aéreo consome uma carga")
	await ticks(40)
	await tap(KEY_K)
	check(player.dash_time > 0.0 and player.air_dashes == 2,"segundo dash somente com Selo no laboratório")

	room.target.reset()
	await teleport(Vector2(733,1536))
	await tap(KEY_J)
	await wait_cut(5)
	check(room.target.count == 1 and player.combat.freeze > 0,"hitstop e um contato confirmado no primeiro corte")
	await screenshot("02-combo")
	await wait_cut(24)
	await tap(KEY_J)
	await ticks(8)
	check(player.combat.style == player.combat.Style.RETURN,"segundo golpe entra pelo buffer")
	await wait_cut(23)
	await tap(KEY_J)
	await ticks(10)
	check(player.combat.style == player.combat.Style.FINISH,"terceiro golpe tem ritmo e pose próprios")
	await ticks(53)
	check(room.target.count == 3,"cada corte do combo acertou exatamente uma vez")

	await teleport(Vector2(733,1536))
	room.blade_target.reset()
	room.blade_target.position = Vector2(810,1255)
	key(KEY_W)
	await tap(KEY_J)
	key(KEY_W,false)
	await wait_cut(9)
	check(player.combat.style == player.combat.Style.UP and room.blade_target.count == 1,"corte superior atinge o alvo acima")
	await screenshot("03-superior")
	var before_pogo: int = room.target.count
	await teleport(Vector2(850,1258))
	key(KEY_S)
	await tap(KEY_J)
	key(KEY_S,false)
	await ticks(20)
	check(room.target.count == before_pogo+1 and player.pogo_pose > 0.0 and player.velocity.y < 0.0,
		"corte inferior rebate com Pogo (%d contatos, vy %.0f)" % [room.target.count,player.velocity.y])

	await teleport(Vector2(470,800))
	await tap(KEY_J)
	await wait_cut(23)
	await tap(KEY_J)
	await ticks(6)
	check(player.combat.style == player.combat.Style.AIR_RETURN and player.combat.air_chain == 2,"combos aéreos respeitam o segundo corte")

	await teleport(Vector2(540,1536))
	key(KEY_J)
	await ticks(64)
	key(KEY_J,false)
	await ticks(3)
	check(player.combat.style == player.combat.Style.CHARGED,"soltar o ataque carrega um golpe após 61 ticks")

	await teleport(room.SPAWN)
	key(KEY_L)
	await ticks(4)
	key(KEY_L,false)
	var missed: bool = not player.hurt(1)
	check(missed and player.health == 5 and player.combat.riposte > 0,"esquiva perfeita evita o dano")
	await ticks(11)
	await tap(KEY_J)
	check(player.combat.style == player.combat.Style.COUNTER,"contra-ataque após a esquiva")
	await teleport(room.SPAWN)
	check(player.hurt(1) and not player.hurt(1) and player.health == 4,"dano único e imunidade")
	await ticks(85)
	key(KEY_H)
	await ticks(90)
	key(KEY_H,false)
	check(player.health == 5 and player.lume == 0,"cura gasta dois Lumes")

	await teleport(Vector2(1458,1536))
	await tap(KEY_F)
	await ticks(23)
	check(player.rope.phase == player.rope.SWING and not player.art.visible,"corda prende no anel e ativa o corpo articulado")
	var original: float = player.rope.length
	key(KEY_W)
	key(KEY_D)
	await ticks(26)
	key(KEY_W,false)
	key(KEY_D,false)
	check(player.rope.phase == player.rope.SWING and player.rope.length < original-80,
		"balanço mantém tensão e permite encurtar")
	await screenshot("04-corda")
	var tangent: float = player.velocity.x
	await tap(KEY_F)
	check(not player.rope.attached() and absf(player.velocity.x) > 40 and absf(tangent) > 60,"soltura preserva impulso do balanço")
	await teleport(Vector2(2170,1536))
	key(KEY_D)
	key(KEY_W)
	await tap(KEY_F)
	key(KEY_D,false)
	key(KEY_W,false)
	await ticks(160)
	check(room.bridged and not room.beam.disabled,"corda aciona contrapeso e habilita a ponte")
	room.blade_target.position = Vector2(1050,1100)
	room.blade_target.add_to_group(&"rope_anchor")
	await teleport(Vector2(605,1536))
	key(KEY_D)
	key(KEY_W)
	await tap(KEY_F)
	key(KEY_D,false)
	key(KEY_W,false)
	await ticks(53)
	check(room.blade_target.position.x < 990,"corda puxa um alvo móvel compatível")
	room.blade_target.remove_from_group(&"rope_anchor")
	room.blade_target.reset()
	await teleport(Vector2(450,1536))
	key(KEY_D)
	key(KEY_S)
	await tap(KEY_F)
	key(KEY_D,false)
	key(KEY_S,false)
	await ticks(50)
	check(not player.rope.busy() and player.art.visible,"lançamento sem alvo recolhe a corda")

	await teleport(room.SPAWN)
	var pad := InputEventJoypadButton.new()
	pad.button_index = JOY_BUTTON_A
	pad.pressed = true
	Input.parse_input_event(pad)
	await ticks(8)
	check(player.velocity.y < -400.0,"mapeamento do controle salta pela mesma ação")
	pad.pressed = false
	Input.parse_input_event(pad)

	await teleport(room.SPAWN)
	if ui.touchscreen and DisplayServer.get_name() != "headless":
		var touches: Array[InputEventScreenTouch] = []
		for at in [Vector2(178,643),Vector2(1205,640)]:
			var touch := InputEventScreenTouch.new()
			touch.index = touches.size()
			touch.position = at*Vector2(DisplayServer.window_get_size())/Vector2(1280,720)
			touch.pressed = true
			touches.append(touch)
			Input.parse_input_event(touch)
		await ticks(12)
		check(player.velocity.y < -400.0 and player.velocity.x > 200.0,"toque simultâneo move e pula")
		for touch in touches:
			touch.pressed = false
			Input.parse_input_event(touch)
		await screenshot("05-toque")
	if DisplayServer.get_name() != "headless":
		await teleport(room.SPAWN)
		var frame_ms := PackedFloat64Array()
		for _i in 160:
			await get_tree().process_frame
			frame_ms.append(get_process_delta_time()*1000.0)
		frame_ms.sort()
		print("Laboratório 160 quadros (%s): mediana %.2f ms, p95 %.2f ms, leitura %.0f FPS" %
			[DisplayServer.window_get_size(),frame_ms[80],frame_ms[151],Engine.get_frames_per_second()])
	get_tree().quit(1 if failed else 0)
