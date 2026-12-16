import Http from './Http';
import { hexToInt, rgbIntToHex } from './Utilities';

export const baseUrl =
	process.env.NODE_ENV === 'production'
		? ''
		: import.meta.env.VITE_DEV_BASE_URL;

export const baseButtonMappings = {
	Up: { pin: -1, key: 0, error: null },
	Down: { pin: -1, key: 0, error: null },
	Left: { pin: -1, key: 0, error: null },
	Right: { pin: -1, key: 0, error: null },
	B1: { pin: -1, key: 0, error: null },
	B2: { pin: -1, key: 0, error: null },
	B3: { pin: -1, key: 0, error: null },
	B4: { pin: -1, key: 0, error: null },
	L1: { pin: -1, key: 0, error: null },
	R1: { pin: -1, key: 0, error: null },
	L2: { pin: -1, key: 0, error: null },
	R2: { pin: -1, key: 0, error: null },
	S1: { pin: -1, key: 0, error: null },
	S2: { pin: -1, key: 0, error: null },
	L3: { pin: -1, key: 0, error: null },
	R3: { pin: -1, key: 0, error: null },
	A1: { pin: -1, key: 0, error: null },
	A2: { pin: -1, key: 0, error: null },
	A3: { pin: -1, key: 0, error: null },
	A4: { pin: -1, key: 0, error: null },
	E1: { pin: -1, key: 0, error: null },
	E2: { pin: -1, key: 0, error: null },
	E3: { pin: -1, key: 0, error: null },
	E4: { pin: -1, key: 0, error: null },
	E5: { pin: -1, key: 0, error: null },
	E6: { pin: -1, key: 0, error: null },
	E7: { pin: -1, key: 0, error: null },
	E8: { pin: -1, key: 0, error: null },
	E9: { pin: -1, key: 0, error: null },
	E10: { pin: -1, key: 0, error: null },
	E11: { pin: -1, key: 0, error: null },
	E12: { pin: -1, key: 0, error: null },
	Fn: { pin: -1, key: 0, error: null },
};

export const baseProfileOptions = {
	alternativePinMappings: [
		{
			Up: { pin: -1, key: 0, error: null },
			Down: { pin: -1, key: 0, error: null },
			Left: { pin: -1, key: 0, error: null },
			Right: { pin: -1, key: 0, error: null },
			B1: { pin: -1, key: 0, error: null },
			B2: { pin: -1, key: 0, error: null },
			B3: { pin: -1, key: 0, error: null },
			B4: { pin: -1, key: 0, error: null },
			L1: { pin: -1, key: 0, error: null },
			R1: { pin: -1, key: 0, error: null },
			L2: { pin: -1, key: 0, error: null },
			R2: { pin: -1, key: 0, error: null },
		},
		{
			Up: { pin: -1, key: 0, error: null },
			Down: { pin: -1, key: 0, error: null },
			Left: { pin: -1, key: 0, error: null },
			Right: { pin: -1, key: 0, error: null },
			B1: { pin: -1, key: 0, error: null },
			B2: { pin: -1, key: 0, error: null },
			B3: { pin: -1, key: 0, error: null },
			B4: { pin: -1, key: 0, error: null },
			L1: { pin: -1, key: 0, error: null },
			R1: { pin: -1, key: 0, error: null },
			L2: { pin: -1, key: 0, error: null },
			R2: { pin: -1, key: 0, error: null },
		},
		{
			Up: { pin: -1, key: 0, error: null },
			Down: { pin: -1, key: 0, error: null },
			Left: { pin: -1, key: 0, error: null },
			Right: { pin: -1, key: 0, error: null },
			B1: { pin: -1, key: 0, error: null },
			B2: { pin: -1, key: 0, error: null },
			B3: { pin: -1, key: 0, error: null },
			B4: { pin: -1, key: 0, error: null },
			L1: { pin: -1, key: 0, error: null },
			R1: { pin: -1, key: 0, error: null },
			L2: { pin: -1, key: 0, error: null },
			R2: { pin: -1, key: 0, error: null },
		},
	],
};

export const basePeripheralMapping = {
	peripheral: {
		i2c0: {
			enabled: 0,
			sda: -1,
			scl: -1,
			speed: 400000,
		},
		i2c1: {
			enabled: 0,
			sda: -1,
			scl: -1,
			speed: 400000,
		},
		spi0: {
			enabled: 0,
			rx: -1,
			cs: -1,
			sck: -1,
			tx: -1,
		},
		spi1: {
			enabled: 0,
			rx: -1,
			cs: -1,
			sck: -1,
			tx: -1,
		},
		usb0: {
			enabled: 0,
			dp: -1,
			enable5v: -1,
			order: 0,
		},
	},
};

export const baseWiiControls = {
	'nunchuk.analogStick.axisType': 1,
	'nunchuk.buttonC': 1,
	'nunchuk.buttonZ': 2,
	'classic.analogLeftStick.x.axisType': 1,
	'classic.analogLeftStick.y.axisType': 2,
	'classic.analogRightStick.x.axisType': 3,
	'classic.analogRightStick.y.axisType': 4,
	'classic.analogLeftTrigger.axisType': 7,
	'classic.analogRightTrigger.axisType': 8,
	'classic.buttonA': 2,
	'classic.buttonB': 1,
	'classic.buttonX': 8,
	'classic.buttonY': 4,
	'classic.buttonL': 64,
	'classic.buttonR': 128,
	'classic.buttonZL': 16,
	'classic.buttonZR': 32,
	'classic.buttonMinus': 256,
	'classic.buttonHome': 4096,
	'classic.buttonPlus': 512,
	'classic.buttonUp': 65536,
	'classic.buttonDown': 131072,
	'classic.buttonLeft': 262144,
	'classic.buttonRight': 524288,
	'guitar.analogStick.x.axisType': 1,
	'guitar.analogStick.y.axisType': 2,
	'guitar.analogWhammyBar.axisType': 14,
	'guitar.buttonOrange': 64,
	'guitar.buttonRed': 2,
	'guitar.buttonBlue': 4,
	'guitar.buttonGreen': 1,
	'guitar.buttonYellow': 8,
	'guitar.buttonPedal': 128,
	'guitar.buttonMinus': 256,
	'guitar.buttonPlus': 512,
	'guitar.buttonStrumUp': 65536,
	'guitar.buttonStrumDown': 131072,
	'drum.analogStick.x.axisType': 1,
	'drum.analogStick.y.axisType': 2,
	'drum.buttonOrange': 64,
	'drum.buttonRed': 2,
	'drum.buttonBlue': 8,
	'drum.buttonGreen': 1,
	'drum.buttonYellow': 4,
	'drum.buttonPedal': 128,
	'drum.buttonMinus': 256,
	'drum.buttonPlus': 512,
	'turntable.analogStick.x.axisType': 1,
	'turntable.analogStick.y.axisType': 2,
	'turntable.analogLeftTurntable.axisType': 13,
	'turntable.analogRightTurntable.axisType': 15,
	'turntable.analogFader.axisType': 7,
	'turntable.analogEffects.axisType': 8,
	'turntable.buttonLeftGreen': 262144,
	'turntable.buttonLeftRed': 65536,
	'turntable.buttonLeftBlue': 524288,
	'turntable.buttonRightGreen': 4,
	'turntable.buttonRightRed': 8,
	'turntable.buttonRightBlue': 2,
	'turntable.buttonEuphoria': 32,
	'turntable.buttonMinus': 256,
	'turntable.buttonPlus': 512,
	'taiko.buttonDonLeft': 262144,
	'taiko.buttonKatLeft': 64,
	'taiko.buttonDonRight': 1,
	'taiko.buttonKatRight': 128,
};

async function resetSettings() {
	return Http.get(`${baseUrl}/api/resetSettings`)
		.then((response) => response.data)
		.catch(console.error);
}

async function getDisplayOptions() {
	try {
                const response = await Http.get(`${baseUrl}/api/getDisplayOptions`);

                response.data.splashDuration = response.data.splashDuration / 1000; // milliseconds to seconds
                response.data.displaySaverTimeout =
                        response.data.displaySaverTimeout / 60000; // milliseconds to minutes

                return response.data;
        } catch (error) {
                console.error(error);
        }
}

async function setDisplayOptions(options, isPreview) {
	let newOptions = sanitizeRequest(options);
	newOptions.enabled = parseInt(options.enabled);
	newOptions.invertDisplay = parseInt(options.invertDisplay);
	newOptions.buttonLayout = parseInt(options.buttonLayout);
	newOptions.buttonLayoutRight = parseInt(options.buttonLayoutRight);
	newOptions.splashMode = parseInt(options.splashMode);
	newOptions.splashDuration = parseInt(options.splashDuration) * 1000; // seconds to milliseconds
        newOptions.displaySaverTimeout =
                parseInt(options.displaySaverTimeout) * 60000; // minutes to milliseconds
        newOptions.splashChoice = parseInt(options.splashChoice);

	if (newOptions.buttonLayoutCustomOptions) {
		newOptions.buttonLayoutCustomOptions.params.layout = parseInt(
			options.buttonLayoutCustomOptions?.params?.layout,
		);
		newOptions.buttonLayoutCustomOptions.paramsRight.layout = parseInt(
			options.buttonLayoutCustomOptions?.paramsRight?.layout,
		);
	}

	delete newOptions.splashImage;
	const url = !isPreview
		? `${baseUrl}/api/setDisplayOptions`
		: `${baseUrl}/api/setPreviewDisplayOptions`;
	return Http.post(url, newOptions)
		.then((response) => {
			console.log(response.data);
			return true;
		})
		.catch((err) => {
			console.error(err);
			return false;
		});
}

async function getSplashImage() {
	try {
		const response = await Http.get(`${baseUrl}/api/getSplashImage`);
		return response.data;
	} catch (error) {
		console.error(error);
	}
}

// ---- Boot animations (uploaded to their own flash region) ----

async function getBootAnimations() {
	try {
		const response = await Http.get(`${baseUrl}/api/getBootAnimations`);
		return response.data;
	} catch (error) {
		console.error(error);
		return null;
	}
}

const BOOT_ANIMATION_RETRIES = 3;
// Errors worth another try; bad input or a failed check will not change.
const BOOT_ANIMATION_RETRYABLE = new Set(['network', 'flash', 'memory']);

async function postBootAnimation(endpoint, body) {
	let error = 'network';
	for (let attempt = 0; attempt < BOOT_ANIMATION_RETRIES; attempt++) {
		if (attempt > 0)
			await new Promise((resolve) => setTimeout(resolve, 300 * attempt));
		try {
			const response = await Http.post(`${baseUrl}/api/${endpoint}`, body);
			if (response.data?.success === true) return { ok: true };
			error = response.data?.error || 'unknown';
		} catch (err) {
			console.error(err);
			error = 'network';
		}
		if (!BOOT_ANIMATION_RETRYABLE.has(error)) break;
	}
	return { ok: false, error };
}

/**
 * Uploads a stored-format blob into a slot: begin, 4 KB chunks, commit.
 * Returns { ok, step, error } where step names the request that failed.
 */
async function uploadBootAnimation({
	slot,
	blob,
	crc,
	name,
	chunkBytes = 4096,
	toBase64,
	onProgress,
}) {
	let result = await postBootAnimation('setBootAnimationBegin', { slot });
	if (!result.ok) return { ok: false, step: 'begin', error: result.error };
	const chunks = Math.ceil(blob.length / chunkBytes);
	for (let index = 0; index < chunks; index++) {
		const offset = index * chunkBytes;
		const data = toBase64(blob.subarray(offset, offset + chunkBytes));
		result = await postBootAnimation('setBootAnimationChunk', {
			slot,
			offset,
			data,
		});
		if (!result.ok) {
			return {
				ok: false,
				step: `chunk ${index + 1}/${chunks}`,
				error: result.error,
			};
		}
		onProgress?.((index + 1) / chunks);
	}
	result = await postBootAnimation('setBootAnimationCommit', {
		slot,
		length: blob.length,
		crc32: crc,
		name,
	});
	if (!result.ok) return { ok: false, step: 'commit', error: result.error };
	return { ok: true };
}

async function clearBootAnimation(slot) {
	return postBootAnimation('setBootAnimationClear', { slot });
}

async function setSplashImage({ splashImage }) {
	return Http.post(`${baseUrl}/api/setSplashImage`, {
		splashImage: btoa(
			String.fromCharCode.apply(null, new Uint8Array(splashImage)),
		),
	})
		.then((response) => {
			return response.data;
		})
		.catch(console.error);
}

async function getGamepadOptions(setLoading) {
	setLoading(true);

	try {
		const response = await Http.get(`${baseUrl}/api/getGamepadOptions`);
		setLoading(false);
		return response.data;
	} catch (error) {
		setLoading(false);
		console.error(error);
	}
}

async function setGamepadOptions(options) {
	return Http.post(`${baseUrl}/api/setGamepadOptions`, sanitizeRequest(options))
		.then((response) => {
			console.log(response.data);
			return true;
		})
		.catch((err) => {
			console.error(err);
			return false;
		});
}

async function getLedOptions(setLoading) {
        setLoading(true);

        try {
                const response = await Http.get(`${baseUrl}/api/getLedOptions`);
                setLoading(false);

                response.data.pledColor = rgbIntToHex(response.data.pledColor) || '#ffffff';
                response.data.gridGradientColorA = rgbIntToHex(response.data.gridGradientColorA || 0) || '#000000';
                response.data.gridGradientColorB = rgbIntToHex(response.data.gridGradientColorB || 0) || '#000000';
                response.data.gridGradientColorC = rgbIntToHex(response.data.gridGradientColorC || 0) || '#000000';
                response.data.gridGradientColorD = rgbIntToHex(response.data.gridGradientColorD || 0) || '#000000';
                response.data.gridButtonPressColor =
                        rgbIntToHex(response.data.gridButtonPressColor || 0) || '#000000';
                response.data.gridLeverNormalColor =
                        rgbIntToHex(response.data.gridLeverNormalColor || 0) || '#000000';
                response.data.gridLeverPressColor =
                        rgbIntToHex(response.data.gridLeverPressColor || 0) || '#000000';
                response.data.gridCaseNormalColor =
                        rgbIntToHex(response.data.gridCaseNormalColor || 0) || '#000000';
                response.data.gridCaseLeverPressColor =
                        rgbIntToHex(response.data.gridCaseLeverPressColor || 0) || '#000000';
                response.data.gridCaseUpIndices = response.data.gridCaseUpIndices || [];
                response.data.gridCaseDownIndices = response.data.gridCaseDownIndices || [];
                response.data.gridCaseRightIndices = response.data.gridCaseRightIndices || [];
                response.data.gridCaseLeftIndices = response.data.gridCaseLeftIndices || [];

                return response.data;
        } catch (error) {
                setLoading(false);
                console.error(error);
	}
}

// getLedOptions() turns these into '#rrggbb' strings for the UI; the firmware
// expects integers. Convert any string colours back (e.g. when the Backup page
// restores an exported LED section) so they are not stored as 0 (black).
const LED_COLOR_KEYS = [
	'pledColor',
	'gridGradientColorA',
	'gridGradientColorB',
	'gridGradientColorC',
	'gridGradientColorD',
	'gridButtonPressColor',
	'gridLeverNormalColor',
	'gridLeverPressColor',
	'gridCaseNormalColor',
	'gridCaseLeverPressColor',
];

async function setLedOptions(options) {
	const request = sanitizeRequest(options);
	LED_COLOR_KEYS.forEach((key) => {
		if (typeof request[key] === 'string') request[key] = hexToInt(request[key]);
	});
	return Http.post(`${baseUrl}/api/setLedOptions`, request)
		.then((response) => {
			console.log(response.data);
			return true;
		})
		.catch((err) => {
			console.error(err);
			return false;
		});
}

async function setLedPhysicalMap(options) {
	return Http.post(`${baseUrl}/api/setLedPhysicalMap`, options)
		.then((response) => response.data?.success === true)
		.catch((err) => {
			console.error(err);
			return false;
		});
}

// Temporary LED test output (not saved). mode: off | range | ruler | preview
async function ledTest(command) {
	return Http.post(`${baseUrl}/api/ledTest`, command)
		.then((response) => response.data?.success === true)
		.catch((err) => {
			console.error(err);
			return false;
		});
}

async function getCustomTheme(setLoading) {
	setLoading(true);

	try {
		const response = await Http.get(`${baseUrl}/api/getCustomTheme`);
		setLoading(false);

		let data = { hasCustomTheme: response.data.enabled, customTheme: {} };

		// Transform ARGB int value to hex for easy use on frontend
		Object.keys(response.data)
			.filter((p) => p !== 'enabled')
			.forEach((button) => {
				data.customTheme[button] = {
					normal: rgbIntToHex(response.data[button].u),
					pressed: rgbIntToHex(response.data[button].d),
				};
			});

		console.log(data);
		return data;
	} catch (error) {
		setLoading(false);
		console.error(error);
	}
}

async function setCustomTheme(customThemeOptions) {
	let options = { enabled: customThemeOptions.hasCustomTheme };

	// Transform RGB hex values to ARGB int before sending back to API
	Object.keys(customThemeOptions.customTheme).forEach((p) => {
		options[p] = {
			u: hexToInt(customThemeOptions.customTheme[p].normal.replace('#', '')),
			d: hexToInt(customThemeOptions.customTheme[p].pressed.replace('#', '')),
		};
	});

	return Http.post(`${baseUrl}/api/setCustomTheme`, sanitizeRequest(options))
		.then((response) => {
			console.log(response.data);
			return true;
		})
		.catch((err) => {
			console.error(err);
			return false;
		});
}

async function getButtonLayouts() {
	try {
		const response = await Http.get(`${baseUrl}/api/getButtonLayouts`);

		return response.data;
	} catch (error) {
		console.error(error);
	}
}

async function getButtonLayoutDefs() {
	try {
		const response = await Http.get(`${baseUrl}/api/getButtonLayoutDefs`);

		return response.data;
	} catch (error) {
		console.error(error);
	}
}

async function getPinMappings() {
	try {
		const { data } = await Http.get(`${baseUrl}/api/getPinMappings`);
		return data;
	} catch (error) {
		console.log(error);
	}
}

async function setPinMappings(mappings) {
	return Http.post(`${baseUrl}/api/setPinMappings`, mappings);
}

async function getProfileOptions() {
	try {
		const { data } = await Http.get(`${baseUrl}/api/getProfileOptions`);
		return data?.alternativePinMappings;
	} catch (error) {
		console.log(error);
	}
}

async function setProfileOptions(mappings) {
	return Http.post(`${baseUrl}/api/setProfileOptions`, {
		alternativePinMappings: mappings,
	});
}

async function getKeyMappings(setLoading) {
	setLoading(true);

	try {
		const response = await Http.get(`${baseUrl}/api/getKeyMappings`);
		setLoading(false);

		let mappings = { ...baseButtonMappings };
		for (let prop of Object.keys(response.data))
			mappings[prop].key = parseInt(response.data[prop]);

		return mappings;
	} catch (error) {
		setLoading(false);
		console.error(error);
	}
}

async function setKeyMappings(mappings) {
	let data = {};
	Object.keys(mappings).map((button) => (data[button] = mappings[button].key));

	return Http.post(`${baseUrl}/api/setKeyMappings`, sanitizeRequest(data))
		.then((response) => {
			console.log(response.data);
			return true;
		})
		.catch((err) => {
			console.error(err);
			return false;
		});
}

async function getAddonsOptions(setLoading) {
	setLoading(true);

	try {
		const response = await Http.get(`${baseUrl}/api/getAddonsOptions`);
		const data = response.data;
		setLoading(false);

		response.data.turboLedColor =
			rgbIntToHex(response.data.turboLedColor) || '#ffffff';

		// Merge saved keyMappings with defaults
		const keyboardHostMap = Object.entries(data.keyboardHostMap).reduce(
			(acc, [key, value]) => ({ ...acc, [key]: { ...acc[key], key: value } }),
			baseButtonMappings,
		);

		return { ...data, keyboardHostMap };
	} catch (error) {
		setLoading(false);
		console.error(error);
	}
}

async function setAddonsOptions(options) {
	if (options.keyboardHostMap) {
		let data = {};
		Object.keys(options.keyboardHostMap).map(
			(button) => (data[button] = options.keyboardHostMap[button].key),
		);
		options.keyboardHostMap = data;
	}

	return Http.post(`${baseUrl}/api/setAddonsOptions`, sanitizeRequest(options))
		.then((response) => {
			console.log(response.data);
			return true;
		})
		.catch((err) => {
			console.error(err);
			return false;
		});
}

async function getMacroAddonOptions(setLoading) {
	setLoading(true);

	try {
		const response = await Http.get(`${baseUrl}/api/getMacroAddonOptions`);
		const data = response.data;
		setLoading(false);

		return data;
	} catch (error) {
		setLoading(false);
		console.error(error);
	}
}

async function setMacroAddonOptions(options) {
	return Http.post(
		`${baseUrl}/api/setMacroAddonOptions`,
		sanitizeRequest(options),
	)
		.then((response) => {
			console.log(response.data);
			return true;
		})
		.catch((err) => {
			console.error(err);
			return false;
		});
}

async function setPS4Options(options) {
	return Http.post(`${baseUrl}/api/setPS4Options`, options)
		.then((response) => {
			console.log(response.data);
			return true;
		})
		.catch((err) => {
			console.error(err);
			return false;
		});
}

async function getWiiControls(setLoading) {
	setLoading(true);

	try {
		const response = await Http.get(`${baseUrl}/api/getWiiControls`);
		setLoading(false);

		let mappings = { ...baseWiiControls, ...response.data };
		return mappings;
	} catch (error) {
		setLoading(false);
		console.error(error);
	}
}

async function setWiiControls(mappings) {
	console.dir(mappings);

	return Http.post(`${baseUrl}/api/setWiiControls`, sanitizeRequest(mappings))
		.then((response) => {
			console.log(response.data);
			return true;
		})
		.catch((err) => {
			console.error(err);
			return false;
		});
}

async function getReactiveLEDs(setLoading) {
	setLoading(true);
	try {
		const response = await Http.get(`${baseUrl}/api/getReactiveLEDs`);
		return response.data;
	} catch (error) {
		console.error(error);
	}
}

async function setReactiveLEDs(leds) {
	console.dir(leds);

	return Http.post(`${baseUrl}/api/setReactiveLEDs`, leds);
}

async function getPeripheralOptions(setLoading) {
	setLoading(true);
	try {
		const response = await Http.get(`${baseUrl}/api/getPeripheralOptions`);
		setLoading(false);

		let mappings = { ...basePeripheralMapping, ...response.data };
		return mappings;
	} catch (error) {
		setLoading(false);
		console.error(error);
	}
}

async function setPeripheralOptions(mappings) {
	console.dir(mappings);

	return Http.post(
		`${baseUrl}/api/setPeripheralOptions`,
		sanitizeRequest(mappings),
	)
		.then((response) => {
			console.log(response.data);
			return true;
		})
		.catch((err) => {
			console.error(err);
			return false;
		});
}

async function getUsedPins(setLoading) {
	setLoading(true);

	try {
		const response = await Http.get(`${baseUrl}/api/getUsedPins`);
		setLoading(false);
		return response.data;
	} catch (error) {
		setLoading(false);
		console.error(error);
	}
}

async function getExpansionPins() {
	try {
		const response = await Http.get(`${baseUrl}/api/getExpansionPins`);
		return response.data;
	} catch (error) {
		console.error(error);
	}
}

async function setExpansionPins(mappings) {
	console.dir(mappings);

	return Http.post(`${baseUrl}/api/setExpansionPins`, mappings);
}

// POST function to get the ADC reading of a hall-effect trigger
async function getHETriggerCalibration(settings) {
	return Http.post(`${baseUrl}/api/getHETriggerCalibration`, settings);
}

// POST function to set our channels, select, and ADC pin
async function setHETriggerCalibration(settings) {
	return Http.post(`${baseUrl}/api/setHETriggerCalibration`, settings);
}

async function getHETriggerOptions() {
	try {
		const response = await Http.get(`${baseUrl}/api/getHETriggerOptions`);
		return response.data;
	} catch (error) {
		console.error(error);
	}
}

async function setHETriggerOptions(triggers) {
	console.dir(triggers);

	return Http.post(`${baseUrl}/api/setHETriggerOptions`, triggers);
}

async function getHeldPins(abortSignal) {
	try {
		const response = await Http.get(`${baseUrl}/api/getHeldPins`, {
			signal: abortSignal,
		});
		return response.data;
	} catch (error) {
		if (error?.name === 'AbortError') return { canceled: true };
		else console.error(error);
	}
}

async function abortGetHeldPins() {
	try {
		await Http.get(`${baseUrl}/api/abortGetHeldPins`);
	} catch (error) {
		// Expected to fail
	}
}

async function reboot(bootMode) {
	return Http.post(`${baseUrl}/api/reboot`, { bootMode })
		.then((response) => response.data)
		.catch(console.error);
}

function sanitizeRequest(request) {
	const newRequest = { ...request };
	delete newRequest.usedPins;
	return newRequest;
}

export default {
	resetSettings,
	getDisplayOptions,
	setDisplayOptions,
	getGamepadOptions,
	setGamepadOptions,
	getLedOptions,
	setLedOptions,
	setLedPhysicalMap,
	ledTest,
	getCustomTheme,
	setCustomTheme,
	getPinMappings,
	setPinMappings,
	getProfileOptions,
	setProfileOptions,
	getKeyMappings,
	setKeyMappings,
	getAddonsOptions,
	setAddonsOptions,
	getMacroAddonOptions,
	setMacroAddonOptions,
	setPS4Options,
	getWiiControls,
	setWiiControls,
	getPeripheralOptions,
	setPeripheralOptions,
	getExpansionPins,
	setExpansionPins,
	getHETriggerCalibration,
	setHETriggerCalibration,
	getHETriggerOptions,
	setHETriggerOptions,
	getReactiveLEDs,
	setReactiveLEDs,
	getButtonLayouts,
	getButtonLayoutDefs,
	getSplashImage,
	setSplashImage,
	getBootAnimations,
	uploadBootAnimation,
	clearBootAnimation,
	getUsedPins,
	getHeldPins,
	abortGetHeldPins,
	reboot,
};
