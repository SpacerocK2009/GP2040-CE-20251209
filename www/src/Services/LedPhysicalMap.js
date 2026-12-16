// Physical LED map helpers (BLOODLORD).
//
// The firmware renders every effect into a logical frame (indices 0..99) and,
// when the physical map is enabled, copies it onto the physical strip using
// `physicalMap[p] = logical index` (-1 = dark).  The UI edits that map as an
// ordered list of rows: each row lights `physical` LEDs from a logical range and
// can be preceded by `gap` dark LEDs.  Rows are derived back from the stored
// map so no extra data has to be saved on the device.

export const MAX_PHYSICAL_LEDS = 256;
export const LOGICAL_LED_MAX = 100;
export const OFF = -1;

// Typical WS2812B current per LED at full white (12mA per channel).
export const LED_FULL_WHITE_MA = 36;

// Case LED brightness relative to the buttons (index = CaseRGBBrightness enum).
export const CASE_BRIGHTNESS = [
	{ value: 0, label: '1', ratio: 1 },
	{ value: 1, label: '3/4', ratio: 3 / 4 },
	{ value: 2, label: '1/2', ratio: 1 / 2 },
	{ value: 3, label: '1/4', ratio: 1 / 4 },
	{ value: 4, label: '1/6', ratio: 1 / 6 },
	{ value: 5, label: '1/8', ratio: 1 / 8 },
	{ value: 6, label: '1/10', ratio: 1 / 10 },
	{ value: 7, label: '1/12', ratio: 1 / 12 },
];

const BUTTON_ORDER = [
	'Up', 'Down', 'Left', 'Right', 'B1', 'B2', 'B3', 'B4',
	'L1', 'R1', 'L2', 'R2', 'S1', 'S2', 'L3', 'R3', 'A1', 'A2',
];

const DIRECTION_KEYS = [
	['gridCaseRightIndices', 'Right'],
	['gridCaseDownIndices', 'Down'],
	['gridCaseLeftIndices', 'Left'],
	['gridCaseUpIndices', 'Up'],
];

const toInt = (value, fallback = -1) => {
	const n = parseInt(value, 10);
	return Number.isNaN(n) ? fallback : n;
};

/**
 * Logical LED groups in logical order, derived from the LED options.
 * kind: 'button' | 'pled' | 'case'
 */
export function buildGroups(options) {
	const groups = [];
	const ledsPerButton = Math.max(1, toInt(options?.ledsPerButton, 1));
	const ledButtonMap = options?.ledButtonMap || {};

	BUTTON_ORDER.forEach((button) => {
		const index = toInt(ledButtonMap[button]);
		if (index < 0) return;
		const start = index * ledsPerButton;
		if (start + ledsPerButton > LOGICAL_LED_MAX) return;
		groups.push({ key: `button-${button}`, kind: 'button', button, start, count: ledsPerButton });
	});

	if (toInt(options?.pledType) === 1) {
		[1, 2, 3, 4].forEach((n) => {
			const index = toInt(options[`pledIndex${n}`]);
			if (index < 0 || index >= LOGICAL_LED_MAX) return;
			groups.push({ key: `pled-${n}`, kind: 'pled', pled: n, start: index, count: 1 });
		});
	}

	const caseStart = toInt(options?.caseRGBIndex);
	const caseCount = Math.max(0, toInt(options?.caseRGBCount, 0));
	if (caseStart >= 0 && caseCount > 0 && caseStart < LOGICAL_LED_MAX) {
		const caseEnd = Math.min(caseStart + caseCount, LOGICAL_LED_MAX);
		// Split the case LEDs into blocks that react to the same lever direction
		// (Grid Gradient case indices are absolute logical indices).
		const directionOf = {};
		DIRECTION_KEYS.forEach(([key, direction]) => {
			(options?.[key] || []).forEach((value) => {
				const index = toInt(value);
				if (index >= caseStart && index < caseEnd && !directionOf[index]) {
					directionOf[index] = direction;
				}
			});
		});
		let blockStart = caseStart;
		for (let i = caseStart + 1; i <= caseEnd; i++) {
			if (i === caseEnd || (directionOf[i] || '') !== (directionOf[blockStart] || '')) {
				groups.push({
					key: `case-${blockStart}`,
					kind: 'case',
					direction: directionOf[blockStart] || '',
					start: blockStart,
					count: i - blockStart,
				});
				blockStart = i;
			}
		}
	}

	groups.sort((a, b) => a.start - b.start || a.count - b.count);
	return groups;
}

/** Group that owns a logical index (first match). */
export function groupOf(groups, logical) {
	return groups.find((g) => logical >= g.start && logical < g.start + g.count);
}

/** Groups whose logical range overlaps a previous group. */
export function overlappingGroups(groups) {
	const result = [];
	for (let i = 1; i < groups.length; i++) {
		const prev = groups[i - 1];
		if (groups[i].start < prev.start + prev.count) result.push(groups[i]);
	}
	return result;
}

/** One row per group, one physical LED per logical LED: identical to the legacy wiring. */
export function defaultRows(groups) {
	let expected = 0;
	return groups.map((g) => {
		// Keep unused logical indices between groups dark, exactly like today.
		const gap = Math.max(0, g.start - expected);
		expected = g.start + g.count;
		return { groupKey: g.key, start: g.start, count: g.count, physical: g.count, gap };
	});
}

/**
 * Compile rows into a physical map.
 * Returns { map, ranges } where ranges[i] = [firstPhysical, lastPhysical] of row i.
 */
export function compileRows(rows, totalCount = 0) {
	const map = [];
	const ranges = [];
	rows.forEach((row) => {
		const gap = Math.max(0, toInt(row.gap, 0));
		const physical = Math.max(0, toInt(row.physical, 0));
		const count = Math.max(1, toInt(row.count, 1));
		for (let i = 0; i < gap; i++) map.push(OFF);
		const first = map.length;
		for (let i = 0; i < physical; i++) {
			map.push(row.start + Math.floor((i * count) / physical));
		}
		ranges.push(physical > 0 ? [first, map.length - 1] : null);
	});
	while (map.length < totalCount) map.push(OFF);
	return { map, ranges };
}

/**
 * Rebuild rows from a stored map. Returns null when the map cannot be
 * expressed as rows (e.g. edited by hand / logical order changed).
 */
export function rowsFromMap(map, groups) {
	const rows = [];
	let gap = 0;
	let i = 0;
	while (i < map.length) {
		const value = map[i];
		if (value === OFF || value === null || value === undefined || value < 0) {
			gap++;
			i++;
			continue;
		}
		const group = groupOf(groups, value);
		if (!group) return null;
		let j = i;
		let last = value;
		while (j + 1 < map.length) {
			const next = map[j + 1];
			if (next < 0 || next === null || next === undefined) break;
			if (groupOf(groups, next) !== group) break;
			if (next < last || next > last + 1) break;
			j++;
			last = next;
		}
		const row = group.kind === 'button'
			? { groupKey: group.key, start: group.start, count: group.count, physical: j - i + 1, gap }
			: { groupKey: group.key, start: value, count: last - value + 1, physical: j - i + 1, gap };
		rows.push(row);
		gap = 0;
		i = j + 1;
	}

	const { map: compiled } = compileRows(rows, map.length);
	const same = compiled.length === map.length && compiled.every((v, k) => v === (map[k] < 0 ? OFF : map[k]));
	return same ? rows : null;
}

/**
 * Add a 0-LED row for every group without one. Such rows do not exist in the
 * stored map, so without this a group set to 0 LEDs could never be edited again.
 * The compiled map is not changed.
 */
export function withMissingRows(rows, groups) {
	const result = [...rows];
	groups.forEach((g) => {
		if (result.some((r) => r.groupKey === g.key)) return;
		let at = 0;
		result.forEach((r, i) => {
			if (r.start < g.start) at = i + 1;
		});
		result.splice(at, 0, { groupKey: g.key, start: g.start, count: g.count, physical: 0, gap: 0 });
	});
	return result;
}

/** Logical case range [start, end), limited to the logical frame. */
export function caseRange(options) {
	const start = toInt(options?.caseRGBIndex);
	const count = Math.max(0, toInt(options?.caseRGBCount, 0));
	if (start < 0 || start >= LOGICAL_LED_MAX) return { start: 0, end: 0 };
	return { start, end: Math.min(start + count, LOGICAL_LED_MAX) };
}

/**
 * Map as it is really output: with interval 2 only every other case LED stays
 * lit, counted along the strip (same rule as setupPhysicalMap() in the firmware).
 */
export function applyCaseInterval(map, options, interval) {
	if (toInt(interval, 1) !== 2) return map;
	const { start, end } = caseRange(options);
	let light = true;
	return map.map((v) => {
		if (v < start || v >= end) return v;
		const result = light ? v : OFF;
		light = !light;
		return result;
	});
}

/**
 * How the case LED count relates to the physical map.
 * physical: physical LEDs lit for the case (after the case LED interval)
 * needed: logical LED count that covers everything the map and the Grid
 *         Gradient lever directions use (the count effects should run over)
 */
export function caseUsage(map, options) {
	const { start } = caseRange(options);
	const enabled = toInt(options?.caseRGBIndex) >= 0;
	const mapped = enabled ? map.filter((v) => v >= start) : [];
	const directions = DIRECTION_KEYS.flatMap(([key]) => options?.[key] || [])
		.map((v) => toInt(v))
		.filter((v) => enabled && v >= start && v < LOGICAL_LED_MAX);
	const last = Math.max(start - 1, ...mapped, ...directions);
	const physical = toInt(options?.caseLedInterval, 1) === 2 ? Math.ceil(mapped.length / 2) : mapped.length;
	return { physical, needed: mapped.length > 0 ? last - start + 1 : 0 };
}

/** Split a row into two halves of its logical range (case blocks etc.). */
export function splitRow(rows, index) {
	const row = rows[index];
	if (!row || row.count < 2) return rows;
	const firstCount = Math.ceil(row.count / 2);
	const firstPhysical = Math.max(1, Math.round((row.physical * firstCount) / row.count));
	const a = { ...row, count: firstCount, physical: firstPhysical };
	const b = {
		...row,
		start: row.start + firstCount,
		count: row.count - firstCount,
		physical: Math.max(1, row.physical - firstPhysical),
		gap: 0,
	};
	return [...rows.slice(0, index), a, b, ...rows.slice(index + 1)];
}

/** Whether row `index` can be merged with the next one. */
export function canMergeWithNext(rows, index) {
	const a = rows[index];
	const b = rows[index + 1];
	return !!a && !!b && a.groupKey === b.groupKey && a.start + a.count === b.start;
}

export function mergeWithNext(rows, index) {
	if (!canMergeWithNext(rows, index)) return rows;
	const a = rows[index];
	const b = rows[index + 1];
	const merged = {
		...a,
		count: a.count + b.count,
		physical: a.physical + b.physical,
		gap: a.gap + b.gap, // keep the strip length the same
	};
	return [...rows.slice(0, index), merged, ...rows.slice(index + 2)];
}

/** Groups that no row lights. */
export function unassignedGroups(groups, rows) {
	return groups.filter(
		(g) => !rows.some((r) => r.groupKey === g.key && toInt(r.physical, 0) > 0),
	);
}

/**
 * Rough worst-case current (all lit LEDs full white at the maximum brightness
 * step, case LEDs reduced by the case brightness setting).
 */
export function estimateCurrentMa(map, options) {
	const { start, end } = caseRange(options);
	const caseRatio = CASE_BRIGHTNESS[toInt(options?.caseRGBBrightness, 0)]?.ratio ?? 1;
	const lit = map.reduce((sum, v) => {
		if (v < 0) return sum;
		return sum + (v >= start && v < end ? caseRatio : 1);
	}, 0);
	const scale = Math.min(255, Math.max(0, toInt(options?.brightnessMaximum, 255))) / 255;
	return Math.round(lit * LED_FULL_WHITE_MA * scale);
}

/** Normalise a map coming from the device / an imported file. */
export function normaliseMap(map) {
	if (!Array.isArray(map)) return [];
	return map.slice(0, MAX_PHYSICAL_LEDS).map((v) => {
		const n = toInt(v);
		return n >= 0 && n < LOGICAL_LED_MAX ? n : OFF;
	});
}
