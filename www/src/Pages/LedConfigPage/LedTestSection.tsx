import { useEffect, useMemo, useRef, useState } from 'react';
import { Alert, Button, ButtonGroup, Form } from 'react-bootstrap';
import { FormikProps } from 'formik';
import { useTranslation } from 'react-i18next';
import invert from 'lodash/invert';

import Section from '../../Components/Section';
import {
	LIGHT_TYPES,
	getPlayerNumber,
	isExtInputLight,
	isPlayerLight,
} from '../../Data/Leds';
import { BUTTON_ACTIONS } from '../../Data/Pins';
import WebApi from '../../Services/WebApi';
import { Light } from '../../Store/useLedStore';
import useProfilesStore, { MaskPayload } from '../../Store/useProfilesStore';
import {
	LedTestCommand,
	LedTestMode,
	MAX_LEDS,
	buildTest,
	estimateCurrentMa,
	getChain,
	getLightEnd,
	getShiftRange,
	shiftLights,
} from './ledChain';
import { LedFormValues } from './ledFormUtils';

import './LedTestSection.scss';

const MODES: LedTestMode[] = ['off', 'light', 'single', 'ruler'];
// The board ends the test by itself this long after the last message
const TIMEOUT_MS = 15000;
const REPEAT_MS = 5000;
const DELAY_MS = 120;
const USB_LIMIT_MA = 500;

const ACTION_NAMES = invert(BUTTON_ACTIONS);

const lightColor = (index: number) =>
	`hsl(${Math.round((index * 137.508) % 360)} 65% 38%)`;

export default function LedTestSection({
	values,
	setFieldValue,
}: {
	values: LedFormValues;
	setFieldValue: FormikProps<LedFormValues>['setFieldValue'];
}) {
	const { t } = useTranslation('');
	const { Lights, ledOptions } = values;

	const [mode, setMode] = useState<LedTestMode>('off');
	const [led, setLed] = useState(0);
	const [selected, setSelected] = useState(0);
	const [failed, setFailed] = useState(false);

	const pins = useProfilesStore((state) => state.profiles[0]);
	const fetchProfiles = useProfilesStore((state) => state.fetchProfiles);
	useEffect(() => {
		fetchProfiles();
	}, []);

	const light: Light | undefined = Lights[selected];
	const chain = useMemo(() => getChain(Lights), [Lights]);
	const unused = chain.filter((owners) => !owners.length).length;
	const overlapping = chain.flatMap((owners, index) =>
		owners.length > 1 ? [index] : [],
	);
	const tooLong = Lights.some((item) => getLightEnd(item) > MAX_LEDS);
	const currentMa = estimateCurrentMa(
		Lights,
		chain,
		ledOptions.brightnessMaximum,
		ledOptions.caseBrightness,
	);
	const [shiftMin, shiftMax] = light ? getShiftRange(Lights, selected) : [0, 0];

	const describe = (item: Light) => {
		const id = item.GPIOPinOrNonButtonIndex;
		if (item.lightType === LIGHT_TYPES.Case)
			return t('LedConfigPage:ledTest.name-case', { id: id + 1 });
		if (isPlayerLight(item.lightType))
			return t('LedConfigPage:ledTest.name-player', {
				player: getPlayerNumber(item.lightType),
			});
		if (item.lightType === LIGHT_TYPES.Turbo)
			return t('LedConfigPage:ledTest.name-turbo');
		if (isExtInputLight(item))
			return t('LedConfigPage:ledTest.name-sensor', { id: id + 1 });

		const pin = pins?.[
			`pin${String(id).padStart(2, '0')}` as keyof typeof pins
		] as MaskPayload | undefined;
		const action = pin && ACTION_NAMES[pin.action];
		return t('LedConfigPage:ledTest.name-pin', {
			id,
			action: action ? t(`PinMapping:actions.${action}`) : '?',
		});
	};

	const describeLed = (index: number) =>
		chain[index]?.length
			? chain[index].map((owner) => describe(Lights[owner])).join(' + ')
			: t('LedConfigPage:ledTest.unused');

	const command = useMemo(
		() => buildTest(mode, led, light, chain.length),
		[mode, led, light, chain.length],
	);
	const latest = useRef<LedTestCommand>(command);
	const testing = useRef(false);

	useEffect(() => {
		latest.current = command;
		// Nothing to end until a test has started
		if (!command.leds && !testing.current) return;
		const send = async () => {
			testing.current = Boolean(latest.current.leds);
			const ok = await WebApi.setLedTest({
				...latest.current,
				timeoutMs: TIMEOUT_MS,
			});
			setFailed(!ok);
		};
		const delay = setTimeout(send, DELAY_MS);
		const repeat = command.leds ? setInterval(send, REPEAT_MS) : undefined;
		return () => {
			clearTimeout(delay);
			clearInterval(repeat);
		};
	}, [command]);

	useEffect(
		() => () => {
			if (testing.current) WebApi.setLedTest({ leds: '' });
		},
		[],
	);

	const selectLed = (index: number) => {
		const next = Math.max(0, Math.min(MAX_LEDS - 1, index || 0));
		setLed(next);
		if (chain[next]?.length) setSelected(chain[next][0]);
	};

	// In the order of the chain, whatever the order the lights were added in
	const selectNextLight = (step: number) => {
		const order = Lights.map((_, index) => index).sort(
			(a, b) => Lights[a].firstLedIndex - Lights[b].firstLedIndex,
		);
		const next =
			order[(order.indexOf(selected) + step + order.length) % order.length];
		setSelected(next);
		setLed(Number(Lights[next].firstLedIndex) || 0);
	};

	return (
		<Section title={t('LedConfigPage:ledTest.header-text')}>
			<p>{t('LedConfigPage:ledTest.description')}</p>
			<ButtonGroup className="flex-wrap mb-2">
				{MODES.map((item) => (
					<Button
						key={item}
						variant={mode === item ? 'primary' : 'outline-primary'}
						aria-pressed={mode === item}
						disabled={item !== 'off' && !Lights.length}
						onClick={() => setMode(item)}
					>
						{t(`LedConfigPage:ledTest.mode-${item}`)}
					</Button>
				))}
			</ButtonGroup>
			<p className="text-secondary">
				{t(`LedConfigPage:ledTest.help-${mode}`)}
			</p>

			{mode === 'single' && (
				<div className="d-flex gap-2 align-items-center mb-3">
					<Button
						variant="secondary"
						disabled={led <= 0}
						onClick={() => selectLed(led - 1)}
					>
						{'−'}
					</Button>
					<Form.Control
						type="number"
						style={{ maxWidth: '6rem' }}
						aria-label={t('LedConfigPage:ledTest.led-number')}
						min={0}
						max={MAX_LEDS - 1}
						value={led}
						onChange={(e) => selectLed(parseInt(e.target.value))}
						// Enter would save the whole page
						onKeyDown={(e) => e.key === 'Enter' && e.preventDefault()}
					/>
					<Button
						variant="secondary"
						disabled={led >= MAX_LEDS - 1}
						onClick={() => selectLed(led + 1)}
					>
						{'+'}
					</Button>
					<span>{describeLed(led)}</span>
				</div>
			)}

			{failed && (
				<Alert variant="danger">{t('LedConfigPage:ledTest.failed')}</Alert>
			)}
			{tooLong && (
				<Alert variant="danger">
					{t('LedConfigPage:ledTest.too-long', { max: MAX_LEDS })}
				</Alert>
			)}
			{overlapping.length > 0 && (
				<Alert variant="warning">
					{t('LedConfigPage:ledTest.overlap', { list: overlapping.join(', ') })}
				</Alert>
			)}

			<div className="mb-2">
				{t('LedConfigPage:ledTest.summary', {
					total: chain.length,
					used: chain.length - unused,
					unused,
				})}
				<br />
				{t('LedConfigPage:ledTest.current', { ma: currentMa })}
				{currentMa > USB_LIMIT_MA &&
					` ${t('LedConfigPage:ledTest.current-over')}`}
			</div>
			<div className="led-chain mb-3">
				{chain.map((owners, index) => {
					const isSelected =
						mode === 'single' ? index === led : owners.includes(selected);
					return (
						<button
							key={index}
							type="button"
							title={`${index}: ${describeLed(index)}`}
							aria-pressed={isSelected}
							className={[
								!owners.length && 'unused',
								owners.length > 1 && 'overlap',
								isSelected && 'selected',
							]
								.filter(Boolean)
								.join(' ')}
							style={
								owners.length
									? { backgroundColor: lightColor(owners[0]) }
									: undefined
							}
							onClick={() => selectLed(index)}
						>
							{index}
						</button>
					);
				})}
			</div>

			{light && (
				<>
					<div className="d-flex flex-wrap gap-2 align-items-center mb-2">
						<Button variant="secondary" onClick={() => selectNextLight(-1)}>
							{t('LedConfigPage:ledTest.previous')}
						</Button>
						<Button variant="secondary" onClick={() => selectNextLight(1)}>
							{t('LedConfigPage:ledTest.next')}
						</Button>
						<strong>{describe(light)}</strong>
						<span>
							{t('LedConfigPage:ledTest.light-leds', {
								first: light.firstLedIndex,
								last: getLightEnd(light) - 1,
							})}
						</span>
					</div>
					<div className="d-flex flex-wrap gap-2 align-items-center">
						<Button
							variant="outline-secondary"
							disabled={shiftMin >= 0}
							onClick={() =>
								setFieldValue('Lights', shiftLights(Lights, selected, -1))
							}
						>
							{t('LedConfigPage:ledTest.shift-back')}
						</Button>
						<Button
							variant="outline-secondary"
							disabled={shiftMax <= 0}
							onClick={() =>
								setFieldValue('Lights', shiftLights(Lights, selected, 1))
							}
						>
							{t('LedConfigPage:ledTest.shift-forward')}
						</Button>
						<span className="text-secondary">
							{t('LedConfigPage:ledTest.shift-help')}
						</span>
					</div>
				</>
			)}
		</Section>
	);
}
