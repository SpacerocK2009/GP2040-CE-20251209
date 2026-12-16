import { useCallback, useContext, useEffect, useMemo, useRef, useState } from 'react';
import { Alert, Button, ButtonGroup, Col, Form, Row, Table } from 'react-bootstrap';
import { useTranslation } from 'react-i18next';

import { AppContext } from '../Contexts/AppContext';
import Section from '../Components/Section';
import { getButtonLabels } from '../Data/Buttons';
import WebApi from '../Services/WebApi';
import {
	MAX_PHYSICAL_LEDS,
	OFF,
	applyCaseInterval,
	buildGroups,
	canMergeWithNext,
	compileRows,
	defaultRows,
	estimateCurrentMa,
	mergeWithNext,
	normaliseMap,
	overlappingGroups,
	rowsFromMap,
	splitRow,
	unassignedGroups,
	withMissingRows,
} from '../Services/LedPhysicalMap';

import './LedPhysicalMapPage.scss';

const TEST_TIMEOUT_MS = 15000;
const TEST_HEARTBEAT_MS = 5000;
const TEST_DEBOUNCE_MS = 120;
const HIGHLIGHT_COLOR = 0x00ffff;

const groupHue = (index) => Math.round((index * 137.508) % 360);

const clampInt = (value, min, max, fallback = min) => {
	const n = parseInt(value, 10);
	if (Number.isNaN(n)) return fallback;
	return Math.min(max, Math.max(min, n));
};

export default function LedPhysicalMapPage() {
	const { t } = useTranslation('');
	const { buttonLabels, setLoading } = useContext(AppContext);
	const { buttonLabelType, swapTpShareLabels } = buttonLabels;

	const [ledOptions, setLedOptions] = useState(null);
	const [enabled, setEnabled] = useState(false);
	const [rows, setRows] = useState([]);
	const [totalCount, setTotalCount] = useState(0);
	const [caseInterval, setCaseInterval] = useState(1); // 2 = every other case LED
	const [customMap, setCustomMap] = useState(null); // stored map that rows cannot express
	const [selectedRow, setSelectedRow] = useState(-1);
	const [dirty, setDirty] = useState(false);
	const [saveMessage, setSaveMessage] = useState('');
	const [testMode, setTestMode] = useState('off');
	const [singleIndex, setSingleIndex] = useState(0);
	const [testStatus, setTestStatus] = useState('');
	const fileInput = useRef(null);

	// ---- load -----------------------------------------------------------------
	useEffect(() => {
		(async () => {
			const data = await WebApi.getLedOptions(setLoading);
			if (!data) return;
			setLedOptions(data);
			const groups = buildGroups(data);
			const storedMap = normaliseMap(data.physicalMap);
			const storedCount = clampInt(data.physicalLedCount, 0, MAX_PHYSICAL_LEDS, 0);
			setEnabled(!!data.physicalMapEnabled);
			setCaseInterval(data.caseLedInterval === 2 ? 2 : 1);
			if (storedMap.length > 0) {
				const restored = rowsFromMap(storedMap, groups);
				if (restored) {
					setRows(withMissingRows(restored, groups));
				} else {
					setRows(defaultRows(groups));
					setCustomMap(storedMap);
				}
			} else {
				setRows(defaultRows(groups));
			}
			setTotalCount(storedCount);
		})();
	}, []);

	// ---- derived ----------------------------------------------------------------
	const groups = useMemo(() => (ledOptions ? buildGroups(ledOptions) : []), [ledOptions]);
	const groupIndex = useMemo(() => Object.fromEntries(groups.map((g, i) => [g.key, i])), [groups]);
	const labels = useMemo(
		() => getButtonLabels(buttonLabelType, swapTpShareLabels),
		[buttonLabelType, swapTpShareLabels],
	);

	const groupLabel = useCallback(
		(group) => {
			if (!group) return '?';
			if (group.kind === 'button') {
				if (['Up', 'Down', 'Left', 'Right'].includes(group.button)) {
					return t('LedPhysicalMap:lever-label', { name: t(`LedPhysicalMap:dir-${group.button}`) });
				}
				return labels[group.button] || group.button;
			}
			if (group.kind === 'pled') return t('LedPhysicalMap:pled-label', { n: group.pled });
			const range = `${group.start}-${group.start + group.count - 1}`;
			return group.direction
				? t('LedPhysicalMap:case-direction-label', { range, direction: t(`LedPhysicalMap:dir-${group.direction}`) })
				: t('LedPhysicalMap:case-label', { range });
		},
		[labels, t],
	);

	const compiled = useMemo(() => compileRows(rows, totalCount), [rows, totalCount]);
	const activeMap = customMap || compiled.map;
	// What the strip really shows (case LEDs thinned out). Saving always keeps
	// the complete activeMap so the rows can be restored.
	const outputMap = useMemo(
		() => applyCaseInterval(activeMap, ledOptions, caseInterval),
		[activeMap, ledOptions, caseInterval],
	);
	// LEDs actually occupied by rows (without trailing dark padding)
	const usedLength = customMap ? customMap.length : compileRows(rows).map.length;
	const stripLength = Math.max(activeMap.length, totalCount);
	const overLimit = stripLength > MAX_PHYSICAL_LEDS;
	const unassigned = useMemo(() => (customMap ? [] : unassignedGroups(groups, rows)), [groups, rows, customMap]);
	const overlaps = useMemo(() => overlappingGroups(groups), [groups]);
	const litCount = outputMap.filter((v) => v >= 0).length;
	const currentMa = estimateCurrentMa(outputMap, ledOptions);

	const physicalToRow = useMemo(() => {
		const lookup = {};
		compiled.ranges.forEach((range, rowIdx) => {
			if (!range) return;
			for (let p = range[0]; p <= range[1]; p++) lookup[p] = rowIdx;
		});
		return lookup;
	}, [compiled]);

	// ---- editing ----------------------------------------------------------------
	const updateRows = (next) => {
		setRows(next);
		setCustomMap(null);
		setDirty(true);
	};

	const setRowField = (index, field, value) => {
		const next = rows.map((r, i) => (i === index ? { ...r, [field]: value } : r));
		updateRows(next);
	};

	const resetToLegacy = () => {
		updateRows(defaultRows(groups));
		setTotalCount(0);
		setSelectedRow(-1);
	};

	// ---- device test output -------------------------------------------------------
	const buildTestCommand = useCallback(() => {
		const count = Math.min(Math.max(stripLength, 1), MAX_PHYSICAL_LEDS);
		const range = selectedRow >= 0 && !customMap ? compiled.ranges[selectedRow] : null;
		switch (testMode) {
			case 'row':
				return range
					? { mode: 'range', count, start: range[0], end: range[1], color: HIGHLIGHT_COLOR, timeoutMs: TEST_TIMEOUT_MS }
					: { mode: 'range', count, start: -1, end: -1, color: HIGHLIGHT_COLOR, timeoutMs: TEST_TIMEOUT_MS };
			case 'single': {
				const index = clampInt(singleIndex, 0, MAX_PHYSICAL_LEDS - 1);
				return {
					mode: 'range',
					count: Math.max(count, index + 1),
					start: index,
					end: index,
					color: 0xffffff,
					timeoutMs: TEST_TIMEOUT_MS,
				};
			}
			case 'ruler':
				return { mode: 'ruler', count, timeoutMs: TEST_TIMEOUT_MS };
			case 'preview':
				return {
					mode: 'preview',
					count,
					map: outputMap.slice(0, MAX_PHYSICAL_LEDS),
					start: range ? range[0] : -1,
					end: range ? range[1] : -1,
					color: 0xffffff,
					timeoutMs: TEST_TIMEOUT_MS,
				};
			default:
				return { mode: 'off' };
		}
	}, [testMode, selectedRow, singleIndex, compiled, outputMap, stripLength, customMap]);

	const lastCommand = useRef({ mode: 'off' });

	// Send on change (debounced) ...
	useEffect(() => {
		const command = buildTestCommand();
		lastCommand.current = command;
		const timer = setTimeout(async () => {
			const ok = await WebApi.ledTest(command);
			setTestStatus(ok ? '' : t('LedPhysicalMap:test-error'));
		}, TEST_DEBOUNCE_MS);
		return () => clearTimeout(timer);
	}, [buildTestCommand]);

	// ... keep alive while a test mode is active (the device times out otherwise) ...
	useEffect(() => {
		if (testMode === 'off') return undefined;
		const timer = setInterval(() => WebApi.ledTest(lastCommand.current), TEST_HEARTBEAT_MS);
		return () => clearInterval(timer);
	}, [testMode]);

	// ... and always stop when leaving the page.
	useEffect(() => () => {
		WebApi.ledTest({ mode: 'off' });
	}, []);

	// ---- save / import / export -----------------------------------------------------
	const save = async () => {
		if (overLimit) return;
		const count = Math.min(stripLength, MAX_PHYSICAL_LEDS);
		const map = activeMap.slice(0, count);
		while (map.length < count) map.push(OFF);
		const ok = await WebApi.setLedPhysicalMap({
			physicalMapEnabled: enabled,
			physicalLedCount: count,
			physicalMap: map,
			caseLedInterval: caseInterval,
		});
		if (ok) setDirty(false);
		setSaveMessage(ok ? t('LedPhysicalMap:save-success') : t('LedPhysicalMap:save-error'));
		setTimeout(() => setSaveMessage(''), 6000);
	};

	const exportMap = () => {
		const payload = {
			type: 'gp2040ce-led-physical-map',
			version: 1,
			physicalMapEnabled: enabled,
			physicalLedCount: Math.min(stripLength, MAX_PHYSICAL_LEDS),
			physicalMap: activeMap.slice(0, MAX_PHYSICAL_LEDS),
			caseLedInterval: caseInterval,
		};
		const blob = new Blob([JSON.stringify(payload, null, 1)], { type: 'application/json' });
		const a = document.createElement('a');
		a.href = URL.createObjectURL(blob);
		const stamp = new Date().toISOString().replace(/[-:T]/g, '').slice(0, 14);
		a.download = `led_physical_map_${stamp}.json`;
		document.body.appendChild(a);
		a.click();
		a.remove();
	};

	const importMap = (event) => {
		const file = event.target.files?.[0];
		if (!file) return;
		const reader = new FileReader();
		reader.onload = () => {
			try {
				const data = JSON.parse(reader.result);
				const map = normaliseMap(data.physicalMap);
				if (map.length === 0) throw new Error('empty');
				const count = clampInt(data.physicalLedCount, 0, MAX_PHYSICAL_LEDS, map.length);
				const restored = rowsFromMap(map, groups);
				if (restored) {
					setRows(withMissingRows(restored, groups));
					setCustomMap(null);
				} else {
					setCustomMap(map);
				}
				setTotalCount(count);
				if (data.caseLedInterval) setCaseInterval(data.caseLedInterval === 2 ? 2 : 1);
				if (typeof data.physicalMapEnabled === 'boolean') setEnabled(data.physicalMapEnabled);
				setDirty(true);
				setSaveMessage(t('LedPhysicalMap:import-success'));
			} catch (e) {
				setSaveMessage(t('LedPhysicalMap:import-error'));
			}
			setTimeout(() => setSaveMessage(''), 6000);
		};
		reader.readAsText(file);
		event.target.value = '';
	};

	// ---- render helpers -------------------------------------------------------------
	const cellStyle = (p) => {
		const logical = activeMap[p];
		if (logical === undefined || logical < 0) return {};
		const rowIdx = physicalToRow[p];
		const group = customMap
			? groups.find((g) => logical >= g.start && logical < g.start + g.count)
			: groups[groupIndex[rows[rowIdx]?.groupKey]];
		const hue = groupHue(group ? groups.indexOf(group) : 0);
		if (outputMap[p] < 0) return { borderColor: `hsl(${hue} 70% 45%)` }; // skipped case LED
		return { backgroundColor: `hsl(${hue} 70% 45%)`, color: '#fff' };
	};

	const cellTitle = (p) => {
		const logical = activeMap[p];
		if (logical === undefined || logical < 0) return t('LedPhysicalMap:cell-off', { p });
		const group = groups.find((g) => logical >= g.start && logical < g.start + g.count);
		return t(outputMap[p] < 0 ? 'LedPhysicalMap:cell-skipped' : 'LedPhysicalMap:cell-lit', { p, logical, label: groupLabel(group) });
	};

	const onCellClick = (p) => {
		if (testMode === 'single') {
			setSingleIndex(p);
			return;
		}
		if (physicalToRow[p] !== undefined && !customMap) setSelectedRow(physicalToRow[p]);
	};

	const selectedRange = selectedRow >= 0 && !customMap ? compiled.ranges[selectedRow] : null;

	// ---- render ---------------------------------------------------------------------
	return (
		<>
			<Section title={t('LedPhysicalMap:header-text')}>
				<p className="text-body-secondary">{t('LedPhysicalMap:intro-text')}</p>

				<Row className="mb-3 align-items-end">
					<Col xs={12} md={4} className="mb-2">
						<Form.Check
							type="switch"
							id="physicalMapEnabled"
							label={t('LedPhysicalMap:enable-label')}
							checked={enabled}
							onChange={(e) => {
								setEnabled(e.target.checked);
								setDirty(true);
							}}
						/>
					</Col>
					<Col xs={12} md={4} className="mb-2">
						<Form.Label htmlFor="totalCount">{t('LedPhysicalMap:total-label')}</Form.Label>
						<Form.Control
							id="totalCount"
							type="number"
							min={0}
							max={MAX_PHYSICAL_LEDS}
							value={totalCount || ''}
							placeholder={t('LedPhysicalMap:total-auto', { used: usedLength })}
							onChange={(e) => {
								setTotalCount(clampInt(e.target.value, 0, MAX_PHYSICAL_LEDS, 0));
								setDirty(true);
							}}
						/>
						<Form.Text>{t('LedPhysicalMap:total-help', { used: usedLength })}</Form.Text>
					</Col>
					<Col xs={12} md={4} className="mb-2 led-map-summary">
						<div>{t('LedPhysicalMap:summary-strip', { total: stripLength, lit: litCount, off: stripLength - litCount })}</div>
						<div>{t('LedPhysicalMap:summary-current', { ma: currentMa })}</div>
					</Col>
				</Row>

				{groups.some((g) => g.kind === 'case') && (
					<Form.Group className="mb-3">
						<Form.Label htmlFor="caseLedInterval">{t('LedPhysicalMap:interval-label')}</Form.Label>
						<Form.Select
							id="caseLedInterval"
							className="led-interval-select"
							value={caseInterval}
							onChange={(e) => {
								setCaseInterval(parseInt(e.target.value, 10));
								setDirty(true);
							}}
						>
							<option value={1}>{t('LedPhysicalMap:interval-all')}</option>
							<option value={2}>{t('LedPhysicalMap:interval-alternate')}</option>
						</Form.Select>
						<Form.Text>{t('LedPhysicalMap:interval-help')}</Form.Text>
					</Form.Group>
				)}

				{overLimit && <Alert variant="danger">{t('LedPhysicalMap:over-limit', { max: MAX_PHYSICAL_LEDS })}</Alert>}
				{customMap && <Alert variant="warning">{t('LedPhysicalMap:custom-map-warning')}</Alert>}
				{overlaps.length > 0 && (
					<Alert variant="warning">
						{t('LedPhysicalMap:overlap-warning', { list: overlaps.map(groupLabel).join(', ') })}
					</Alert>
				)}
				{unassigned.length > 0 && (
					<Alert variant="warning">
						{t('LedPhysicalMap:unassigned-warning', { list: unassigned.map(groupLabel).join(', ') })}
					</Alert>
				)}
				{currentMa > 500 && <Alert variant="info">{t('LedPhysicalMap:current-note')}</Alert>}

				<h6>{t('LedPhysicalMap:strip-header')}</h6>
				<div className="led-strip mb-3" role="list">
					{Array.from({ length: Math.min(stripLength, MAX_PHYSICAL_LEDS) }, (_, p) => {
						const lit = outputMap[p] !== undefined && outputMap[p] >= 0;
						const selected = selectedRange && p >= selectedRange[0] && p <= selectedRange[1];
						const single = testMode === 'single' && p === singleIndex;
						return (
							<button
								type="button"
								role="listitem"
								key={p}
								title={cellTitle(p)}
								className={`led-cell ${lit ? 'lit' : 'off'} ${selected ? 'selected' : ''} ${single ? 'single' : ''} ${p % 10 === 0 ? 'ten' : ''}`}
								style={cellStyle(p)}
								onClick={() => onCellClick(p)}
							>
								{p}
							</button>
						);
					})}
				</div>

				{!customMap && (
					<div className="table-responsive">
						<Table size="sm" className="led-row-table align-middle">
							<thead>
								<tr>
									<th>{t('LedPhysicalMap:col-target')}</th>
									<th>{t('LedPhysicalMap:col-logical')}</th>
									<th>{t('LedPhysicalMap:col-gap')}</th>
									<th>{t('LedPhysicalMap:col-physical')}</th>
									<th>{t('LedPhysicalMap:col-range')}</th>
									<th></th>
								</tr>
							</thead>
							<tbody>
								{rows.map((row, index) => {
									const group = groups[groupIndex[row.groupKey]];
									const range = compiled.ranges[index];
									return (
										<tr
											key={`${row.groupKey}-${row.start}-${index}`}
											className={index === selectedRow ? 'table-active' : ''}
											onClick={() => setSelectedRow(index)}
										>
											<td>
												<span
													className="led-swatch"
													style={{ backgroundColor: `hsl(${groupHue(groupIndex[row.groupKey] ?? 0)} 70% 45%)` }}
												/>
												{groupLabel(group)}
											</td>
											<td className="text-nowrap">
												{row.count > 1 ? `${row.start}-${row.start + row.count - 1}` : row.start}
											</td>
											<td>
												<Form.Control
													size="sm"
													type="number"
													min={0}
													max={MAX_PHYSICAL_LEDS}
													value={row.gap}
													aria-label={t('LedPhysicalMap:col-gap')}
													onFocus={() => setSelectedRow(index)}
													onChange={(e) => setRowField(index, 'gap', clampInt(e.target.value, 0, MAX_PHYSICAL_LEDS, 0))}
												/>
											</td>
											<td>
												<Form.Control
													size="sm"
													type="number"
													min={0}
													max={MAX_PHYSICAL_LEDS}
													value={row.physical}
													aria-label={t('LedPhysicalMap:col-physical')}
													onFocus={() => setSelectedRow(index)}
													onChange={(e) => setRowField(index, 'physical', clampInt(e.target.value, 0, MAX_PHYSICAL_LEDS, 0))}
												/>
											</td>
											<td className="text-nowrap">
												{range ? (range[0] === range[1] ? range[0] : `${range[0]}-${range[1]}`) : '-'}
											</td>
											<td className="text-nowrap">
												{group?.kind === 'case' && row.count > 1 && (
													<Button
														size="sm"
														variant="outline-secondary"
														className="me-1"
														onClick={(e) => {
															e.stopPropagation();
															updateRows(splitRow(rows, index));
														}}
													>
														{t('LedPhysicalMap:split-button')}
													</Button>
												)}
												{canMergeWithNext(rows, index) && (
													<Button
														size="sm"
														variant="outline-secondary"
														onClick={(e) => {
															e.stopPropagation();
															updateRows(mergeWithNext(rows, index));
														}}
													>
														{t('LedPhysicalMap:merge-button')}
													</Button>
												)}
											</td>
										</tr>
									);
								})}
							</tbody>
						</Table>
					</div>
				)}

				<div className="d-flex flex-wrap gap-2 align-items-center">
					<Button onClick={save} disabled={overLimit}>
						{t('Common:button-save-label')}
					</Button>
					<Button variant="outline-secondary" onClick={resetToLegacy}>
						{t('LedPhysicalMap:reset-button')}
					</Button>
					<Button variant="outline-secondary" onClick={exportMap}>
						{t('LedPhysicalMap:export-button')}
					</Button>
					<Button variant="outline-secondary" onClick={() => fileInput.current?.click()}>
						{t('LedPhysicalMap:import-button')}
					</Button>
					<input ref={fileInput} type="file" accept=".json,application/json" hidden onChange={importMap} />
					{dirty && <span className="text-warning">{t('LedPhysicalMap:unsaved')}</span>}
					{saveMessage && <span className="alert alert-info py-1 px-2 mb-0">{saveMessage}</span>}
				</div>
				<Form.Text>{t('LedPhysicalMap:save-help')}</Form.Text>
			</Section>

			<Section title={t('LedPhysicalMap:test-header')}>
				<p className="text-body-secondary">{t('LedPhysicalMap:test-intro', { seconds: TEST_TIMEOUT_MS / 1000 })}</p>
				<ButtonGroup className="flex-wrap mb-3">
					{['off', 'row', 'single', 'ruler', 'preview'].map((mode) => (
						<Button
							key={mode}
							variant={testMode === mode ? 'primary' : 'outline-primary'}
							onClick={() => setTestMode(mode)}
						>
							{t(`LedPhysicalMap:test-mode-${mode}`)}
						</Button>
					))}
				</ButtonGroup>
				<p>{t(`LedPhysicalMap:test-help-${testMode}`)}</p>
				{testMode === 'single' && (
					<div className="d-flex gap-2 align-items-center mb-2">
						<Button variant="outline-secondary" onClick={() => setSingleIndex((i) => Math.max(0, i - 1))}>
							−
						</Button>
						<Form.Control
							type="number"
							style={{ maxWidth: '7rem' }}
							min={0}
							max={MAX_PHYSICAL_LEDS - 1}
							value={singleIndex}
							aria-label={t('LedPhysicalMap:single-index-label')}
							onChange={(e) => setSingleIndex(clampInt(e.target.value, 0, MAX_PHYSICAL_LEDS - 1, 0))}
						/>
						<Button
							variant="outline-secondary"
							onClick={() => setSingleIndex((i) => Math.min(MAX_PHYSICAL_LEDS - 1, i + 1))}
						>
							+
						</Button>
						<span>{cellTitle(singleIndex)}</span>
					</div>
				)}
				{testStatus && <Alert variant="warning">{testStatus}</Alert>}
			</Section>
		</>
	);
}
