extends CanvasLayer

signal dialogue_ended
signal story_flags_changed

const FONT := preload("res://art/ui/Lora_400Regular.ttf")
const DISPLAY := preload("res://art/ui/CormorantGaramond_400Regular.ttf")
const FEATHERS := [preload("res://art/ui/pena_vazia.png"), preload("res://art/ui/pena_cheia.png")]
const LUME := [preload("res://art/ui/lume_vazio.png"), preload("res://art/ui/lume_cheio.png")]
const PORTRAITS := {
	"neutral": preload("res://art/npc/neutral.png"),
	"attentive": preload("res://art/npc/attentive.png"),
	"solemn": preload("res://art/npc/solemn.png")
}

@onready var hud: Control = $HUD
@onready var prompt: Label = $HUD/Prompt
@onready var status: Label = $HUD/Status
@onready var dialogue: PanelContainer = $Dialogue
@onready var content: VBoxContainer = $Dialogue/Margins/Row/Column
@onready var portrait: TextureRect = $Dialogue/Margins/Row/Portrait
@onready var line: Label = $Dialogue/Margins/Row/Column/Speech
@onready var choices: VBoxContainer = $Dialogue/Margins/Row/Column/Choices
@onready var title: TextureRect = $HUD/Title
@onready var feathers: HBoxContainer = $HUD/Feathers
@onready var lume_icons: HBoxContainer = $HUD/Lume

var story: Dictionary
var flags: Dictionary
var dialogue_key := ""
var page := 0
var message_tween: Tween
var pad := false
var touchscreen := false
var ready_for_dialogue := false
var touch_buttons: Node2D
var action_buttons: Dictionary[StringName, TouchScreenButton] = {}

func _ready() -> void:
	story = JSON.parse_string(FileAccess.get_file_as_string("res://scenes/peregrino.json"))
	dialogue.hide()
	title.hide()
	touchscreen = DisplayServer.is_touchscreen_available() or "--touch" in OS.get_cmdline_user_args()
	if touchscreen:
		make_touch_controls()
	set_vitals(5,5,2)

func _input(event: InputEvent) -> void:
	if event is InputEventJoypadButton:
		pad = true
	elif event is InputEventKey and event.pressed:
		pad = false
	if not ready_for_dialogue or not dialogue.visible:
		return
	if event.is_action_pressed(&"cancel"):
		close_dialogue()
		get_viewport().set_input_as_handled()
	elif event.is_action_pressed(&"interact") or (pad and event is InputEventJoypadButton and event.pressed and event.button_index == JOY_BUTTON_A):
		var focused := get_viewport().gui_get_focus_owner()
		if focused is Button and focused.get_parent() == choices:
			focused.pressed.emit()
		else:
			advance()
		get_viewport().set_input_as_handled()
	elif event is InputEventKey and event.pressed and not event.echo and event.physical_keycode >= KEY_1:
		var pick: int = event.physical_keycode - KEY_1
		if pick < choices.get_child_count():
			var button := choices.get_child(pick) as Button
			button.pressed.emit()
			get_viewport().set_input_as_handled()

func make_touch_controls() -> void:
	touch_buttons = Node2D.new()
	add_child(touch_buttons)
	var configs := [
		[&"left", Vector2(71,643),"◀",""], [&"right",Vector2(178,643),"▶",""],
		[&"jump",Vector2(1205,640),"Pulo",""],
		[&"attack",Vector2(1100,640),"","espada"],[&"dash",Vector2(1205,528),"","investida"],
		[&"heal",Vector2(998,640),"","cristal"],[&"interact",Vector2(1100,528),"Usar",""],
		[&"up",Vector2(125,546),"↑",""],[&"down",Vector2(290,643),"↓",""],
		[&"rope",Vector2(1100,416),"Corda",""],[&"evade",Vector2(998,528),"Esquiva",""],
		[&"laboratory",Vector2(1212,66),"Treino",""],
		[&"training_mode",Vector2(1090,66),"Modo",""],
	]
	for cfg in configs:
		if cfg[0] == &"training_mode" and get_parent().name != &"HeroLab":
			continue
		var touch := TouchScreenButton.new()
		touch.action = cfg[0]
		touch.position = cfg[1]
		var area := CircleShape2D.new()
		area.radius = 44
		touch.shape = area
		touch.passby_press = true
		var emblem := Sprite2D.new()
		touch.add_child(emblem)
		if not cfg[3].is_empty():
			emblem.texture = load("res://art/ui/"+cfg[3]+".png")
			emblem.scale = Vector2.ONE * 52.0 / emblem.texture.get_width()
		else:
			emblem.texture = preload("res://art/ui/anel.png")
			emblem.scale = Vector2.ONE * 67.0 / emblem.texture.get_width()
			var caption := Label.new()
			caption.text = cfg[2]
			caption.add_theme_font_override("font",FONT)
			caption.add_theme_font_size_override("font_size",16)
			caption.position = Vector2(-34,-15)
			caption.size = Vector2(68,30)
			caption.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
			caption.mouse_filter = Control.MOUSE_FILTER_IGNORE
			touch.add_child(caption)
		touch.pressed.connect(func(): emblem.modulate = Color(1.18,1.10,0.84))
		touch.released.connect(func(): emblem.modulate = Color.WHITE)
		touch_buttons.add_child(touch)
		action_buttons[touch.action] = touch
	sync_technique_buttons()

func sync_technique_buttons() -> void:
	if not touchscreen or not get_parent().has_node("Player"):
		return
	var actor = get_parent().get_node("Player")
	for action in [&"dash",&"evade",&"rope"]:
		action_buttons[action].visible = actor.has_rope if action == &"rope" else actor.has_dash


func set_intro(active: bool) -> void:
	title.visible = active
	feathers.visible = not active
	lume_icons.visible = not active
	$HUD/Portrait.visible = not active
	if touch_buttons:
		touch_buttons.visible = not active

func set_vitals(health: int, maximum: int, lume: int) -> void:
	fill_icons(feathers, FEATHERS, maximum, health, Vector2(29,38))
	fill_icons(lume_icons, LUME, 4, lume, Vector2(19,20))

func fill_icons(row: HBoxContainer, textures: Array, count: int, filled: int, dim: Vector2) -> void:
	while row.get_child_count() < count:
		var slot := TextureRect.new()
		slot.custom_minimum_size = dim
		slot.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
		slot.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
		row.add_child(slot)
	for i in row.get_child_count():
		var child := row.get_child(i) as TextureRect
		child.visible = i < count
		child.texture = textures[int(i < filled)]

func show_hint(text: String, with_action := true) -> void:
	prompt.visible = not text.is_empty() and not dialogue.visible
	var suffix := "Usar" if touchscreen else "△" if pad else "E"
	prompt.text = (suffix + "  ·  " if with_action else "") + text

func notify(text: String) -> void:
	if message_tween:
		message_tween.kill()
	status.text = text
	status.modulate.a = 1.0
	message_tween = create_tween()
	message_tween.tween_interval(2.25)
	message_tween.tween_property(status,"modulate:a",0.0,0.4)

func begin_dialogue(saved_flags: Dictionary) -> void:
	flags = saved_flags
	for rule in story["entries"]:
		var passes := true
		for f in rule["all"]:
			passes = passes and flags.has(f)
		for f in rule["none"]:
			passes = passes and not flags.has(f)
		if passes:
			visit(rule["node"])
			dialogue.show()
			prompt.hide()
			ready_for_dialogue = true
			return

func visit(key: String) -> void:
	dialogue_key = key
	page = 0
	show_page()

func show_page() -> void:
	var node: Dictionary = story["nodes"][dialogue_key]
	var words: Array = node["lines"]
	portrait.texture = PORTRAITS.get(node["portrait"],PORTRAITS["neutral"])
	line.text = str(words[page]) if page < words.size() else ""
	for child in choices.get_children():
		choices.remove_child(child)
		child.queue_free()
	if page + 1 < words.size():
		add_choice("Continuar",advance)
	else:
		var options: Array = node["choices"]
		if options.is_empty():
			add_choice("Encerrar",finish.bind(null))
		else:
			for option in options:
				add_choice(option["text"], finish.bind(option["next"]))
	choices.get_child(0).grab_focus()

func add_choice(label: String, handler: Callable) -> void:
	var button := Button.new()
	button.text = label
	button.alignment = HORIZONTAL_ALIGNMENT_LEFT
	button.custom_minimum_size.y = 34
	button.pressed.connect(handler)
	choices.add_child(button)

func advance() -> void:
	var words: Array = story["nodes"][dialogue_key]["lines"]
	if page + 1 < words.size():
		page += 1
		show_page()

func finish(next: Variant) -> void:
	for action in story["nodes"][dialogue_key]["on_finish"]:
		if action["type"] == "set_flag":
			flags[action["flag"]] = true
			story_flags_changed.emit()
	if next == null:
		close_dialogue()
	else:
		visit(str(next))

func close_dialogue() -> void:
	ready_for_dialogue = false
	dialogue.hide()
	dialogue_ended.emit()
