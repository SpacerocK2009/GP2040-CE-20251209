import { useCallback, useEffect, useMemo, useRef, useState } from 'react';
import { Alert, Button, Col, Form, ProgressBar, Row } from 'react-bootstrap';
import { useTranslation } from 'react-i18next';
import { Link } from 'react-router-dom';

import Section from '../Components/Section';
import WebApi from '../Services/WebApi';
import {
	BOOT_ANIMATION_SLOTS,
	OLED_HEIGHT,
	OLED_WIDTH,
	convertGif,
	decodeGif,
	isPixelOn,
	toBase64,
	truncateUtf8,
} from '../Services/BootAnimation';

import './BootAnimationPage.scss';

const NAME_MAX_BYTES = 39; // BOOT_ANIMATION_STORE_NAME_LEN - 1
const PREVIEW_SCALE = 3;

const seconds = (ms) => (ms / 1000).toFixed(1);
const kilobytes = (bytes) => (bytes / 1024).toFixed(1);

function OledPreview({ frames }) {
	const canvasRef = useRef(null);

	useEffect(() => {
		const canvas = canvasRef.current;
		if (!canvas || !frames?.length) return undefined;
		const ctx = canvas.getContext('2d');
		const image = ctx.createImageData(OLED_WIDTH, OLED_HEIGHT);
		let index = 0;
		let timer = null;

		const draw = () => {
			const { bits, delay } = frames[index];
			for (let y = 0; y < OLED_HEIGHT; y++) {
				for (let x = 0; x < OLED_WIDTH; x++) {
					const o = (y * OLED_WIDTH + x) * 4;
					const v = isPixelOn(bits, x, y) ? 255 : 0;
					image.data[o] = v;
					image.data[o + 1] = v;
					image.data[o + 2] = v;
					image.data[o + 3] = 255;
				}
			}
			ctx.putImageData(image, 0, 0);
			// Hold the last frame a moment before repeating, like the device holds it.
			const wait = index === frames.length - 1 ? Math.max(delay, 1000) : delay;
			index = (index + 1) % frames.length;
			timer = setTimeout(draw, wait);
		};
		draw();
		return () => clearTimeout(timer);
	}, [frames]);

	return (
		<canvas
			ref={canvasRef}
			className="boot-animation-preview"
			width={OLED_WIDTH}
			height={OLED_HEIGHT}
			style={{
				width: OLED_WIDTH * PREVIEW_SCALE,
				height: OLED_HEIGHT * PREVIEW_SCALE,
			}}
		/>
	);
}

function SlotEditor({ slot, status, limits, onChanged }) {
	const { t } = useTranslation('');
	const slotLabel = t(`BootAnimation:slot-${slot.key}`);
	const fileRef = useRef(null);

	const [file, setFile] = useState(null); // { name, decoded }
	const [decodeError, setDecodeError] = useState('');
	const [threshold, setThreshold] = useState(128);
	const [invert, setInvert] = useState(false);
	const [dither, setDither] = useState(false);
	const [progress, setProgress] = useState(null);
	const [message, setMessage] = useState(null); // { variant, text }

	const converted = useMemo(
		() =>
			file ? convertGif(file.decoded, { threshold, invert, dither }) : null,
		[file, threshold, invert, dither],
	);

	const tooLarge = converted && converted.blob.length > limits.maxBytes;
	const tooManyFrames = converted && converted.frames.length > limits.maxFrames;
	const busy = progress !== null;

	const reset = () => {
		setFile(null);
		setDecodeError('');
		if (fileRef.current) fileRef.current.value = '';
	};

	const onFile = async (event) => {
		setMessage(null);
		setDecodeError('');
		const selected = event.target.files?.[0];
		if (!selected) {
			setFile(null);
			return;
		}
		try {
			const decoded = decodeGif(await selected.arrayBuffer());
			setFile({ name: selected.name, decoded });
		} catch (error) {
			setFile(null);
			setDecodeError(t('BootAnimation:decode-error', { error: error.message }));
		}
	};

	const upload = async () => {
		if (!converted || tooLarge || tooManyFrames) return;
		setMessage(null);
		setProgress(0);
		const result = await WebApi.uploadBootAnimation({
			slot: slot.id,
			blob: converted.blob,
			crc: converted.crc,
			name: truncateUtf8(file.name.replace(/\.gif$/i, ''), NAME_MAX_BYTES),
			chunkBytes: limits.chunkBytes,
			toBase64,
			onProgress: setProgress,
		});
		setProgress(null);
		if (result.ok) {
			setMessage({
				variant: 'success',
				text: t('BootAnimation:upload-success'),
			});
			reset();
		} else {
			setMessage({
				variant: 'danger',
				text: t('BootAnimation:upload-failed', {
					step: result.step,
					error: t(`BootAnimation:error-${result.error}`, {
						defaultValue: result.error,
					}),
				}),
			});
		}
		onChanged();
	};

	const clear = async () => {
		if (!window.confirm(t('BootAnimation:clear-confirm', { slot: slotLabel })))
			return;
		setMessage(null);
		const { ok } = await WebApi.clearBootAnimation(slot.id);
		setMessage(
			ok
				? { variant: 'success', text: t('BootAnimation:clear-success') }
				: { variant: 'danger', text: t('BootAnimation:clear-failed') },
		);
		onChanged();
	};

	let statusText = t('BootAnimation:status-none');
	if (status?.stored) {
		statusText = t('BootAnimation:status-stored', {
			name: status.stored.name || '-',
			frames: status.stored.frames,
			seconds: seconds(status.stored.totalMs),
			kb: kilobytes(status.stored.bytes),
		});
	} else if (status?.builtin) {
		statusText = t('BootAnimation:status-builtin', {
			frames: status.builtin.frames,
			seconds: seconds(status.builtin.totalMs),
		});
	}

	return (
		<Section title={slotLabel}>
			<p className={status?.stored ? 'fw-bold' : 'text-muted'}>{statusText}</p>

			<Form.Group
				className="mb-3"
				controlId={`boot-animation-file-${slot.key}`}
			>
				<Form.Label>{t('BootAnimation:file-label')}</Form.Label>
				<Form.Control
					ref={fileRef}
					type="file"
					accept="image/gif"
					onChange={onFile}
					disabled={busy || !limits.available}
				/>
				<Form.Text className="text-muted">
					{t('BootAnimation:file-help')}
				</Form.Text>
			</Form.Group>

			{decodeError && <Alert variant="danger">{decodeError}</Alert>}

			{converted && (
				<Row className="mb-3">
					<Col md="auto" className="mb-3">
						<div className="mb-1">{t('BootAnimation:preview-label')}</div>
						<OledPreview frames={converted.frames} />
						<div className="small mt-1">
							{t('BootAnimation:summary', {
								frames: converted.frames.length,
								seconds: seconds(converted.totalMs),
								kb: kilobytes(converted.blob.length),
								maxKb: kilobytes(limits.maxBytes),
							})}
						</div>
					</Col>
					<Col>
						<Form.Group
							className="mb-2"
							controlId={`boot-animation-threshold-${slot.key}`}
						>
							<Form.Label>
								{t('BootAnimation:threshold-label', { value: threshold })}
							</Form.Label>
							<Form.Range
								min={1}
								max={254}
								value={threshold}
								disabled={dither || busy}
								onChange={(e) => setThreshold(parseInt(e.target.value, 10))}
							/>
							<Form.Text className="text-muted">
								{t('BootAnimation:threshold-help')}
							</Form.Text>
						</Form.Group>
						<Form.Check
							id={`boot-animation-invert-${slot.key}`}
							type="switch"
							label={t('BootAnimation:invert-label')}
							checked={invert}
							disabled={busy}
							onChange={(e) => setInvert(e.target.checked)}
						/>
						<Form.Check
							id={`boot-animation-dither-${slot.key}`}
							type="switch"
							label={t('BootAnimation:dither-label')}
							checked={dither}
							disabled={busy}
							onChange={(e) => setDither(e.target.checked)}
						/>
					</Col>
				</Row>
			)}

			{tooLarge && (
				<Alert variant="danger">{t('BootAnimation:too-large')}</Alert>
			)}
			{tooManyFrames && (
				<Alert variant="danger">
					{t('BootAnimation:too-many-frames', { max: limits.maxFrames })}
				</Alert>
			)}

			{busy && (
				<ProgressBar
					className="mb-3"
					now={Math.round(progress * 100)}
					label={t('BootAnimation:uploading', {
						percent: Math.round(progress * 100),
					})}
				/>
			)}

			<div className="d-flex flex-wrap gap-2">
				{converted && (
					<>
						<Button
							variant="primary"
							onClick={upload}
							disabled={busy || tooLarge || tooManyFrames || !limits.available}
						>
							{t('BootAnimation:upload-button')}
						</Button>
						<Button variant="secondary" onClick={reset} disabled={busy}>
							{t('BootAnimation:cancel-button')}
						</Button>
					</>
				)}
				{status?.stored && (
					<Button variant="outline-danger" onClick={clear} disabled={busy}>
						{t('BootAnimation:clear-button')}
					</Button>
				)}
			</div>

			{message && (
				<Alert variant={message.variant} className="mt-3 mb-0">
					{message.text}
				</Alert>
			)}
		</Section>
	);
}

export default function BootAnimationPage() {
	const { t } = useTranslation('');
	const [info, setInfo] = useState(null);
	const [loadFailed, setLoadFailed] = useState(false);

	const load = useCallback(async () => {
		const data = await WebApi.getBootAnimations();
		setLoadFailed(!data);
		if (data) setInfo(data);
	}, []);

	useEffect(() => {
		load();
	}, [load]);

	const limits = {
		available: info?.available !== false,
		maxBytes: info?.maxBytes ?? 61440,
		maxFrames: info?.maxFrames ?? 255,
		chunkBytes: info?.chunkBytes ?? 4096,
	};

	return (
		<>
			<Section title={t('BootAnimation:header-text')}>
				<p>{t('BootAnimation:intro-text')}</p>
				<Alert variant="info" className="mb-2">
					{t('BootAnimation:splash-note')}{' '}
					<Link to="/display-config">
						{t('Navigation:display-config-label')}
					</Link>
				</Alert>
				<Alert variant="secondary" className="mb-0">
					{t('BootAnimation:duration-note')}
				</Alert>
				{loadFailed && (
					<Alert variant="danger" className="mt-2 mb-0">
						{t('BootAnimation:load-error')}
					</Alert>
				)}
				{info && !limits.available && (
					<Alert variant="danger" className="mt-2 mb-0">
						{t('BootAnimation:unavailable')}
					</Alert>
				)}
			</Section>
			{BOOT_ANIMATION_SLOTS.map((slot) => (
				<SlotEditor
					key={slot.key}
					slot={slot}
					status={info?.slots?.[slot.id]}
					limits={limits}
					onChanged={load}
				/>
			))}
		</>
	);
}
