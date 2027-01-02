extends RefCounted

static func setup() -> void:
	bind(&"left", [KEY_A, KEY_LEFT], [JOY_BUTTON_DPAD_LEFT], JOY_AXIS_LEFT_X, -1)
	bind(&"right", [KEY_D, KEY_RIGHT], [JOY_BUTTON_DPAD_RIGHT], JOY_AXIS_LEFT_X, 1)
	bind(&"up", [KEY_W, KEY_UP], [JOY_BUTTON_DPAD_UP], JOY_AXIS_LEFT_Y, -1)
	bind(&"down", [KEY_S, KEY_DOWN], [JOY_BUTTON_DPAD_DOWN], JOY_AXIS_LEFT_Y, 1)
	bind(&"evade", [KEY_L], [JOY_BUTTON_B])
	bind(&"rope", [KEY_F], [JOY_BUTTON_LEFT_SHOULDER])
	bind(&"laboratory", [KEY_F2], [JOY_BUTTON_BACK])
	bind(&"training_mode", [KEY_F3], [JOY_BUTTON_RIGHT_STICK])
	bind(&"jump", [KEY_SPACE], [JOY_BUTTON_A])
	bind(&"attack", [KEY_J, KEY_X], [JOY_BUTTON_X])
	bind(&"dash", [KEY_K, KEY_SHIFT], [JOY_BUTTON_RIGHT_SHOULDER])
	bind(&"heal", [KEY_H], [], JOY_AXIS_TRIGGER_LEFT, 1)
	bind(&"interact", [KEY_E, KEY_ENTER], [JOY_BUTTON_Y])
	bind(&"cancel", [KEY_ESCAPE], [JOY_BUTTON_B])
	bind(&"retry", [KEY_R], [JOY_BUTTON_START])

static func bind(action: StringName, keys: Array, buttons: Array, axis := -1, direction := 0) -> void:
	if InputMap.has_action(action):
		return
	InputMap.add_action(action, 0.24)
	for code in keys:
		var event := InputEventKey.new()
		event.physical_keycode = code
		InputMap.action_add_event(action, event)
	for code in buttons:
		var event := InputEventJoypadButton.new()
		event.button_index = code
		InputMap.action_add_event(action, event)
	if axis >= 0:
		var event := InputEventJoypadMotion.new()
		event.axis = axis
		event.axis_value = direction
		InputMap.action_add_event(action, event)
