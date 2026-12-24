export default {
	'header-text': 'Boot Animation',
	'intro-text':
		'Write the GIF animation the OLED shows at boot, one per input mode. The GIF is converted here to 128x64 black and white, so you can check the preview before writing it. A written animation takes precedence over the one built into the firmware.',
	'splash-note':
		'To show it, enable the splash mode in Display Configuration. Changes appear from the next boot.',
	'duration-note':
		'The animation always plays to the end and holds its last frame. This happens even when the "Splash Duration" in Display Configuration is shorter. To switch right after the animation, set it to 1 second; 0 loops the animation.',
	unavailable:
		'This firmware cannot use the animation storage area (the firmware is too large), so animations cannot be written.',
	'load-error': 'Could not read the animation status from the controller.',
	'slot-xinput': 'XInput',
	'slot-ps5': 'PS5 (including P5General)',
	'slot-switchpro': 'Switch Pro',
	'slot-default': 'Other modes',
	'status-stored':
		'Written: {{name}} ({{frames}} frames, {{seconds}} s, {{kb}} KB)',
	'status-builtin':
		'Built into the firmware ({{frames}} frames, {{seconds}} s)',
	'status-none': 'No animation (shows the static splash image)',
	'file-label': 'Choose a GIF file',
	'file-help':
		'Recommended: 128x64 pixels, white on black, 1-3 s, 33 ms or more per frame. Other sizes are scaled down keeping the aspect ratio.',
	'threshold-label': 'Black/white threshold: {{value}}',
	'threshold-help': 'Pixels at or above this brightness light up.',
	'invert-label': 'Invert (art drawn black on white)',
	'dither-label': 'Dithering (shades as dot density)',
	'preview-label': 'How it looks on the OLED',
	summary: '{{frames}} frames, {{seconds}} s, {{kb}} KB (limit {{maxKb}} KB)',
	'too-large': 'The data is over the limit. Use fewer frames or less movement.',
	'too-many-frames': 'More than {{max}} frames.',
	'decode-error': 'Could not read the GIF: {{error}}',
	'upload-button': 'Write',
	uploading: 'Writing… {{percent}}%',
	'cancel-button': 'Discard selection',
	'clear-button': 'Delete written animation',
	'clear-confirm':
		'Delete the animation written to {{slot}}? It goes back to the built-in animation, or the static image if there is none.',
	'upload-success': 'Written. It will show from the next boot.',
	'upload-failed':
		'Writing failed ({{step}}: {{error}}). Please try again. If it keeps failing, restart the controller and try again.',
	'error-network': 'connection error',
	'error-param': 'invalid request',
	'error-unavailable': 'storage area unavailable',
	'error-memory': 'out of memory',
	'error-flash': 'flash write failed',
	'error-verify': 'written data did not check out',
	'clear-success': 'Deleted.',
	'clear-failed': 'Deleting failed.',
};
