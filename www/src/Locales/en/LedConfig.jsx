export default {
	rgb: {
		'header-text': 'RGB LED Configuration',
		'data-pin-label': 'Data GPIO Pin (-1 for disabled)',
		'led-format-label': 'LED Format',
		'led-layout-label': 'LED Layout',
		'leds-per-button-label': 'LEDs Per Button',
		'led-brightness-maximum-label': 'Max Brightness',
		'led-brightness-steps-label': 'Brightness Steps',
	},
	player: {
		'header-text': 'Player LEDs',
		'pwm-sub-header-text':
			'For PWM LEDs, set each LED to a dedicated GPIO pin.',
		'rgb-sub-header-text':
			'For RGB LEDs, the indexes must be after the last LED button defined in <1>RGB LED Button Order</1> section and likely <3>starts at index {{rgbLedStartIndex}}</3>.',
		'pled-type-label': 'Player LED Type',
		'pled-type-off': 'Off',
		'pled-type-pwm': 'PWM',
		'pled-type-rgb': 'RGB',
		'pled-color-label': 'RGB PLED Color',
	},
	case: {
		'header-text': 'Case RGB LEDs',
		'sub-header-text':
			'For Case RGB LEDs, set a starting index and the case RGB count. The index must be after the last LED button defined but can be before or after the player LEDs and turbo LED.',
		'case-index-label': 'RGB LED Index',
		'case-count-label': 'RGB LED Count',
		'case-type-label': 'Color Type',
		'case-type-off': 'Off',
		'case-type-ambient': 'Ambient',
		'case-type-linked': 'Linked',
		'brightness-label': 'Case Brightness',
		'brightness-help-text':
			'Case brightness is relative to the buttons and lever (1 = same). Button and lever brightness does not change.',
		'count-mapped-text':
			'With LED Physical Mapping the case actually lights {{physical}} LEDs. The count here is the number of logical LEDs the effects are calculated for, so it does not need to match.',
		'count-over-limit':
			'There are 100 logical LEDs in total. With this index the count can be at most {{max}}; anything above is ignored.',
		'count-too-few':
			'The map or the lever direction settings use {{needed}} case LEDs. With a lower count some case LEDs stay dark.',
		'count-fix-button': 'Set count to {{needed}}',
	},
	'pled-pin-label': 'PLED #{{pin}} GPIO Pin',
	'pled-index-label': 'PLED #{{index}} Index',
        'rgb-order': {
                'header-text': 'RGB LED Button Order',
                'sub-header-text':
                        'Here you can define which buttons have RGB LEDs and in what order they run from the control board. This is required for certain LED animations and static theme support.',
                'sub-header1-text':
                        'Drag and drop list items to assign and reorder the RGB LEDs.',
                'available-header-text': 'Available Buttons',
                'assigned-header-text': 'Assigned Buttons',
        },
        'turn-off-when-suspended': 'Turn Off When Suspended',
        grid: {
                'header-text': 'Grid Gradient Preset',
                'sub-header-text':
                        'Configure the built-in grid gradient animation preset. These colors and indices are stored on the controller and can be cycled to with the normal LED animation hotkeys.',
                'gradient-a': 'Gradient Color A',
                'gradient-b': 'Gradient Color B',
                'gradient-c': 'Gradient Color C',
                'gradient-d': 'Gradient Color D',
                'button-press': 'Button Press Color',
                'lever-normal': 'Lever Normal Color',
                'lever-press': 'Lever Press Color',
                'case-normal': 'Case Normal Color',
                'case-press': 'Case Lever Press Color',
                'speed-label': 'Gradient Speed',
                'preset-label': 'Grid layout preset',
                'preset-a': 'Preset A: levers + 11-button layout',
                'preset-b': 'Preset B: 7×4 lever+button grid',
                'speed-very-slow': 'Very Slow',
                'speed-slow': 'Slow',
                'speed-normal': 'Normal',
                'speed-fast': 'Fast',
                'speed-very-fast': 'Very Fast',
                'case-gradient-label': 'Case LEDs without a direction',
                'case-gradient-off': 'Case Normal Color',
                'case-gradient-forward': 'Same gradient as the buttons',
                'case-gradient-reverse': 'Same gradient as the buttons (reversed flow)',
                'case-gradient-help':
                        'Case LEDs without a direction are those not listed under Up/Down/Left/Right below. The gradient uses the same colors A-D and speed as the buttons.',
                'case-help-text':
                        'Case LED indices are absolute logical LED numbers, not offsets from the Case RGB index. Leave entries blank to skip LEDs for that direction.',
                'case-up-label': 'Case LEDs for Up',
                'case-down-label': 'Case LEDs for Down',
                'case-right-label': 'Case LEDs for Right',
                'case-left-label': 'Case LEDs for Left',
        },
};
