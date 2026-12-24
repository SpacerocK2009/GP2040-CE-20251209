import { CASE_BRIGHTNESS_RATIOS, LIGHT_TYPES } from '../../Data/Leds';
import { Light } from '../../Store/useLedStore';

// Must match FRAME_MAX in NeoPico.h
export const MAX_LEDS = 256;

// Usual draw of one WS2812B LED at full white
const LED_FULL_WHITE_MA = 36;

const TEST_COLORS = {
	off: 0x000000,
	single: 0xffffff,
	light: 0x00ffff,
	tens: 0xff0000,
	fives: 0x00ff00,
	other: 0x333333,
};

export type LedTestMode = 'off' | 'single' | 'light' | 'ruler';

export type LedTestCommand = { leds: string; colors?: number[] };

const firstLed = (light: Light) =>
	Math.max(0, Number(light.firstLedIndex) || 0);
const ledsOnLight = (light: Light) =>
	Math.max(0, Number(light.numLedsOnLight) || 0);

// One past the last LED of a light
export const getLightEnd = (light: Light) =>
	firstLed(light) + ledsOnLight(light);

// The lights on each LED, from the first LED to the last one in use
export const getChain = (lights: Light[]): number[][] => {
	const length = Math.min(MAX_LEDS, Math.max(0, ...lights.map(getLightEnd)));
	const chain: number[][] = Array.from({ length }, () => []);
	lights.forEach((light, index) => {
		const end = Math.min(length, getLightEnd(light));
		for (let led = firstLed(light); led < end; led++) chain[led].push(index);
	});
	return chain;
};

// Highest total current: every light at full white and the maximum brightness
export const estimateCurrentMa = (
	lights: Light[],
	chain: number[][],
	brightnessMaximum: number,
	caseBrightness = 0,
) => {
	const caseRatio = CASE_BRIGHTNESS_RATIOS[caseBrightness] ?? 1;
	const lit = chain.reduce((sum, owners) => {
		if (!owners.length) return sum;
		const isCase = owners.every(
			(index) => lights[index].lightType === LIGHT_TYPES.Case,
		);
		return sum + (isCase ? caseRatio : 1);
	}, 0);
	return Math.round((lit * LED_FULL_WHITE_MA * brightnessMaximum) / 100);
};

// How far a light and all lights after it can move, as [lowest, highest] offset
export const getShiftRange = (
	lights: Light[],
	selected: number,
): [number, number] => {
	const start = firstLed(lights[selected]);
	const before = lights.filter((light) => firstLed(light) < start);
	const free = Math.min(
		start,
		Math.max(0, start - Math.max(0, ...before.map(getLightEnd))),
	);
	const end = Math.max(
		...lights.filter((light) => firstLed(light) >= start).map(getLightEnd),
	);
	return [free ? -free : 0, Math.max(0, MAX_LEDS - end)];
};

export const shiftLights = (
	lights: Light[],
	selected: number,
	offset: number,
): Light[] => {
	const start = firstLed(lights[selected]);
	return lights.map((light) =>
		firstLed(light) >= start
			? { ...light, firstLedIndex: firstLed(light) + offset }
			: light,
	);
};

export const buildTest = (
	mode: LedTestMode,
	led: number,
	light: Light | undefined,
	chainLength: number,
): LedTestCommand => {
	const paint = (length: number, colorOf: (index: number) => number) =>
		Array.from({ length: Math.min(MAX_LEDS, length) }, (_, i) =>
			colorOf(i),
		).join('');

	switch (mode) {
		case 'single':
			return {
				leds: paint(Math.max(chainLength, led + 1), (i) => (i === led ? 1 : 0)),
				colors: [TEST_COLORS.off, TEST_COLORS.single],
			};
		case 'light': {
			if (!light) return { leds: '' };
			const end = getLightEnd(light);
			return {
				leds: paint(Math.max(chainLength, end), (i) =>
					i >= firstLed(light) && i < end ? 1 : 0,
				),
				colors: [TEST_COLORS.off, TEST_COLORS.light],
			};
		}
		case 'ruler':
			return {
				leds: paint(chainLength, (i) =>
					i % 10 === 0 ? 1 : i % 5 === 0 ? 2 : 3,
				),
				colors: [
					TEST_COLORS.off,
					TEST_COLORS.tens,
					TEST_COLORS.fives,
					TEST_COLORS.other,
				],
			};
		default:
			return { leds: '' };
	}
};
