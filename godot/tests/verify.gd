extends Node

var failed := false
var room
var player
var ui
var event_count := 0
var evidence := OS.get_environment("TRAVESSIA_EVIDENCE")

func _ready() -> void:
	Input.use_accumulated_input = false
	room = get_parent()
	player = room.player
	ui = room.ui
	call_deferred("run")

func check(value: bool, message: String) -> void:
	if not value:
		failed = true
		push_error("FALHOU: " + message)
	else:
		print("OK: " + message)

func ticks(count: int) -> void:
	for _i in count:
		await get_tree().physics_frame

func key(code: Key, down := true) -> void:
	var event := InputEventKey.new()
	event.physical_keycode = code
	event.keycode = code
	event.pressed = down
	Input.parse_input_event(event)

func tap(code: Key) -> void:
	key(code,true)
	await ticks(2)
	key(code,false)
	await ticks(2)

func screenshot(name: String) -> void:
	if evidence.is_empty() or DisplayServer.get_name() == "headless":
		return
	await RenderingServer.frame_post_draw
	var image := get_viewport().get_texture().get_image()
	image.save_png(evidence+"/"+name+".png")

func teleport(at: Vector2) -> void:
	player.restore(at)
	player.camera.reset_smoothing()
	await ticks(10)

func jump_height(hold: int) -> float:
	var start_y: float = player.position.y
	key(KEY_SPACE)
	await ticks(hold)
	key(KEY_SPACE,false)
	var low := start_y
	for _i in 132:
		await get_tree().physics_frame
		low = minf(low,player.position.y)
	return start_y-low

func run() -> void:
	if not evidence.is_empty():
		DirAccess.make_dir_recursive_absolute(evidence)
	check(room.intro and player.inputs_locked,"cutscene bloqueia comandos")
	var start: float = player.position.x
	await ticks(179)
	check(player.position.x > start+25 and room.intro,"AnimationPlayer move o protagonista na cena")
	await screenshot("01-abertura")
	await ticks(370)
	check(not room.intro and not player.inputs_locked,"cutscene devolve controle")
	await teleport(Vector2(347,1456))
	await screenshot("02-nascente")
	await tap(KEY_E)
	check(ui.dialogue.visible and ui.dialogue_key == "first","diálogo original abriu perto do Peregrino")
	await screenshot("03-peregrino")
	await tap(KEY_1)
	await tap(KEY_1)
	check(ui.dialogue_key == "offer","escolha chegou ao pedido original (%s, página %d)" % [ui.dialogue_key, ui.page])
	await tap(KEY_1)
	await tap(KEY_1)
	await tap(KEY_1)
	check(room.flags.has("ecos_do_passado.accepted"),"ramificação persiste a missão")
	if ui.dialogue.visible:
		await tap(KEY_ESCAPE)
	await teleport(Vector2(624,1456))
	await tap(KEY_E)
	check(room.checkpoint==Vector2(624,1456) and player.health==5,"descanso registra posição e recupera penas")

	key(KEY_K)
	await ticks(8)
	check(not player.has_dash and player.dash_time == 0.0, "dash bloqueado no começo")
	key(KEY_K, false)

	var short: float = await jump_height(3)
	await teleport(Vector2(624,1456))
	var long: float = await jump_height(45)
	check(long > short + 55 and short > 60,"pulo variável por teclado (%d/%d px)" % [short,long])
	await teleport(Vector2(624,1456))
	var pad := InputEventJoypadButton.new()
	pad.button_index = JOY_BUTTON_A
	pad.pressed = true
	Input.parse_input_event(pad)
	await ticks(8)
	check(player.velocity.y < -300,"evento nativo de gamepad fez saltar")
	pad.pressed = false
	Input.parse_input_event(pad)
	await teleport(Vector2(624,1456))
	if ui.touchscreen and DisplayServer.get_name() != "headless":
		var touch := InputEventScreenTouch.new()
		touch.index = 1
		var dims := DisplayServer.window_get_size()
		touch.position = Vector2(1205,640)*Vector2(dims)/Vector2(1280,720)
		touch.pressed = true
		Input.parse_input_event(touch)
		await ticks(8)
		check(player.velocity.y < -300,"TouchScreenButton fez saltar com toque")
		touch.pressed = false
		Input.parse_input_event(touch)
		await screenshot("04-toque")

	await teleport(Vector2(1424,1248))
	await tap(KEY_E)
	check(player.has_dash,"marco original libera dash")
	key(KEY_K)
	await ticks(6)
	check(player.dash_time>0 and player.velocity.x>1000,"dash funciona após descoberta")
	key(KEY_K,false)

	await teleport(Vector2(1715,1872))
	await ticks(24)
	casco_reset()
	var initial_health: int = room.casco.health
	await tap(KEY_J)
	await ticks(38)
	check(room.casco.health==initial_health-1,"AnimationPlayer abre um contato da espada por corte")
	await screenshot("05-combate")
	await teleport(Vector2(1715,1872))
	casco_reset()
	await ticks(75)
	check(player.health == 4 and player.immune > 0.0,"investida do Casco causa dano e invulnerabilidade")
	player.position = Vector2(624,1456)
	player.velocity = Vector2.ZERO
	await ticks(42)
	key(KEY_H)
	await ticks(90)
	key(KEY_H, false)
	check(player.health == 5 and player.lume == 0, "cura recupera uma pena e consome dois Lumes")
	var file := ConfigFile.new()
	check(file.load(room.save_path)==OK and file.get_value("nascente","dash",false)
		and file.get_value("nascente","checkpoint",Vector2.ZERO)==Vector2(624,1456),"save local reabre com checkpoint e dash")
	print("FPS apresentados neste ambiente: ", Engine.get_frames_per_second(), " | física: ", Engine.physics_ticks_per_second)
	# Let the dummy audio driver drain the final cure cue before engine shutdown.
	await get_tree().create_timer(1.0).timeout
	get_tree().quit(1 if failed else 0)

func casco_reset() -> void:
	room.casco.reset()
	player.face_direction(1)
