// Boot animation helpers: GIF decoding, OLED (128x64, 1-bit) conversion and
// the frame format the firmware stores (see BootAnimationStore.h).
//
// Each frame: 1024-byte 1-bit image (rows top to bottom, MSB = leftmost
// pixel), XORed with the previous frame and PackBits-packed. The stored blob is
// a list of { u16 delayMs, u16 size, size bytes } records, little endian.
// Kept identical to tools/bootanim/gif2bootanim.py.

export const OLED_WIDTH = 128;
export const OLED_HEIGHT = 64;
export const FRAME_BYTES = (OLED_WIDTH * OLED_HEIGHT) / 8;
export const MIN_DELAY_MS = 20; // GIF convention: smaller delays play as 100 ms
export const DEFAULT_DELAY_MS = 100;
export const MAX_GIF_SIDE = 1024;

// Slots, in BootAnimationId order.
export const BOOT_ANIMATION_SLOTS = [
	{ id: 0, key: 'xinput' },
	{ id: 1, key: 'ps5' },
	{ id: 2, key: 'switchpro' },
	{ id: 3, key: 'default' },
];

// ---------------------------------------------------------------- GIF decode

function lzwDecode(minCodeSize, data, pixelCount) {
	const out = new Uint8Array(pixelCount);
	const clearCode = 1 << minCodeSize;
	const endCode = clearCode + 1;
	const prefix = new Uint16Array(4096);
	const suffix = new Uint8Array(4096);
	const stack = new Uint8Array(4097);

	let codeSize = minCodeSize + 1;
	let codeMask = (1 << codeSize) - 1;
	let nextCode = endCode + 1;
	let oldCode = -1;
	let first = 0;
	let bits = 0;
	let datum = 0;
	let pos = 0;
	let outPos = 0;

	for (let i = 0; i < clearCode; i++) suffix[i] = i;

	while (outPos < pixelCount) {
		while (bits < codeSize) {
			if (pos >= data.length) return out; // truncated: keep what we have
			datum |= data[pos++] << bits;
			bits += 8;
		}
		let code = datum & codeMask;
		datum >>= codeSize;
		bits -= codeSize;

		if (code === clearCode) {
			codeSize = minCodeSize + 1;
			codeMask = (1 << codeSize) - 1;
			nextCode = endCode + 1;
			oldCode = -1;
			continue;
		}
		if (code === endCode) break;

		if (oldCode === -1) {
			if (code >= clearCode) return out; // corrupt
			out[outPos++] = suffix[code];
			oldCode = code;
			first = code;
			continue;
		}

		let top = 0;
		const inCode = code;
		if (code >= nextCode) {
			if (code > nextCode) return out; // corrupt
			stack[top++] = first;
			code = oldCode;
		}
		while (code >= clearCode) {
			stack[top++] = suffix[code];
			code = prefix[code];
		}
		first = suffix[code];
		stack[top++] = first;

		if (nextCode < 4096) {
			prefix[nextCode] = oldCode;
			suffix[nextCode] = first;
			nextCode++;
			if ((nextCode & codeMask) === 0 && nextCode < 4096) {
				codeSize++;
				codeMask = (1 << codeSize) - 1;
			}
		}
		oldCode = inCode;

		while (top > 0 && outPos < pixelCount) out[outPos++] = stack[--top];
	}
	return out;
}

/**
 * Decodes every frame of a GIF, composited the way browsers show it.
 * Returns { width, height, frames: [{ rgba: Uint8ClampedArray, delay }] }.
 */
export function decodeGif(buffer) {
	const bytes = new Uint8Array(buffer);
	let p = 0;
	const u8 = () => {
		if (p >= bytes.length) throw new Error('gif-truncated');
		return bytes[p++];
	};
	const u16 = () => u8() | (u8() << 8);
	const readTable = (size) => {
		const table = bytes.subarray(p, p + size * 3);
		if (table.length !== size * 3) throw new Error('gif-truncated');
		p += size * 3;
		return table;
	};
	const readSubBlocks = () => {
		const chunks = [];
		let total = 0;
		for (let len = u8(); len !== 0; len = u8()) {
			const chunk = bytes.subarray(p, p + len);
			p += len;
			chunks.push(chunk);
			total += chunk.length;
		}
		const data = new Uint8Array(total);
		let o = 0;
		chunks.forEach((c) => {
			data.set(c, o);
			o += c.length;
		});
		return data;
	};

	const signature = String.fromCharCode(...bytes.subarray(0, 6));
	if (signature !== 'GIF87a' && signature !== 'GIF89a')
		throw new Error('gif-invalid');
	p = 6;
	const width = u16();
	const height = u16();
	if (!width || !height || width > MAX_GIF_SIDE || height > MAX_GIF_SIDE) {
		throw new Error('gif-too-large');
	}
	const screenFlags = u8();
	u8(); // background colour index (treated as transparent, like browsers)
	u8(); // aspect ratio
	const globalTable =
		screenFlags & 0x80 ? readTable(1 << ((screenFlags & 7) + 1)) : null;

	const canvas = new Uint8ClampedArray(width * height * 4);
	const frames = [];
	let gce = { disposal: 0, delay: 0, transparent: -1 };
	let pendingDisposal = null;

	for (;;) {
		const block = p < bytes.length ? u8() : 0x3b;
		if (block === 0x3b) break;
		if (block === 0x21) {
			const label = u8();
			if (label === 0xf9) {
				const data = readSubBlocks();
				if (data.length >= 4) {
					gce = {
						disposal: (data[0] >> 2) & 7,
						delay: (data[1] | (data[2] << 8)) * 10,
						transparent: data[0] & 1 ? data[3] : -1,
					};
				}
			} else {
				readSubBlocks();
			}
			continue;
		}
		if (block !== 0x2c) throw new Error('gif-invalid');

		const left = u16();
		const top = u16();
		const w = u16();
		const h = u16();
		const flags = u8();
		const table =
			flags & 0x80 ? readTable(1 << ((flags & 7) + 1)) : globalTable;
		const interlaced = (flags & 0x40) !== 0;
		const minCodeSize = u8();
		if (minCodeSize < 2 || minCodeSize > 11) throw new Error('gif-invalid');
		const indices = lzwDecode(minCodeSize, readSubBlocks(), w * h);
		if (!table) throw new Error('gif-invalid');

		// Apply the previous frame's disposal before drawing this one.
		if (pendingDisposal) {
			const d = pendingDisposal;
			if (d.disposal === 2) {
				for (let y = d.top; y < d.top + d.h && y < height; y++) {
					for (let x = d.left; x < d.left + d.w && x < width; x++) {
						canvas.fill(0, (y * width + x) * 4, (y * width + x) * 4 + 4);
					}
				}
			} else if (d.disposal === 3 && d.saved) {
				canvas.set(d.saved);
			}
		}
		const saved = gce.disposal === 3 ? canvas.slice() : null;

		const rowOrder = [];
		if (interlaced) {
			[
				[0, 8],
				[4, 8],
				[2, 4],
				[1, 2],
			].forEach(([start, step]) => {
				for (let y = start; y < h; y += step) rowOrder.push(y);
			});
		} else {
			for (let y = 0; y < h; y++) rowOrder.push(y);
		}
		rowOrder.forEach((row, i) => {
			const y = top + row;
			if (y >= height) return;
			for (let x = 0; x < w; x++) {
				const px = left + x;
				if (px >= width) continue;
				const index = indices[i * w + x];
				if (index === gce.transparent || index * 3 + 2 >= table.length)
					continue;
				const o = (y * width + px) * 4;
				canvas[o] = table[index * 3];
				canvas[o + 1] = table[index * 3 + 1];
				canvas[o + 2] = table[index * 3 + 2];
				canvas[o + 3] = 255;
			}
		});

		let delay = gce.delay || DEFAULT_DELAY_MS;
		if (delay < MIN_DELAY_MS) delay = DEFAULT_DELAY_MS;
		frames.push({ rgba: canvas.slice(), delay });
		pendingDisposal = { disposal: gce.disposal, left, top, w, h, saved };
		gce = { disposal: 0, delay: 0, transparent: -1 };
	}

	if (frames.length === 0) throw new Error('gif-no-frames');
	return { width, height, frames };
}

// ------------------------------------------------------ OLED conversion

// RGBA (any size) -> 128x64 grey levels, transparent counts as black, aspect
// kept with black bars (box filter when shrinking).
export function toOledGray(rgba, width, height) {
	const gray = new Float32Array(width * height);
	for (let i = 0; i < width * height; i++) {
		const a = rgba[i * 4 + 3] / 255;
		// ITU-R 601-2 luma, same weights as Pillow's "L" conversion
		const l =
			(rgba[i * 4] * 19595 +
				rgba[i * 4 + 1] * 38470 +
				rgba[i * 4 + 2] * 7471 +
				0x8000) >>
			16;
		gray[i] = l * a;
	}

	const out = new Float32Array(OLED_WIDTH * OLED_HEIGHT);
	if (width === OLED_WIDTH && height === OLED_HEIGHT) {
		out.set(gray);
		return out;
	}
	const scale = Math.min(OLED_WIDTH / width, OLED_HEIGHT / height);
	const dw = Math.max(1, Math.round(width * scale));
	const dh = Math.max(1, Math.round(height * scale));
	const ox = Math.floor((OLED_WIDTH - dw) / 2);
	const oy = Math.floor((OLED_HEIGHT - dh) / 2);
	for (let y = 0; y < dh; y++) {
		const sy0 = (y * height) / dh;
		const sy1 = ((y + 1) * height) / dh;
		for (let x = 0; x < dw; x++) {
			const sx0 = (x * width) / dw;
			const sx1 = ((x + 1) * width) / dw;
			let sum = 0;
			let area = 0;
			for (let sy = Math.floor(sy0); sy < Math.ceil(sy1); sy++) {
				const wy = Math.min(sy + 1, sy1) - Math.max(sy, sy0);
				for (let sx = Math.floor(sx0); sx < Math.ceil(sx1); sx++) {
					const wx = Math.min(sx + 1, sx1) - Math.max(sx, sx0);
					sum += gray[sy * width + sx] * wx * wy;
					area += wx * wy;
				}
			}
			out[(oy + y) * OLED_WIDTH + ox + x] = area > 0 ? sum / area : 0;
		}
	}
	return out;
}

/** Grey levels -> packed 1-bit frame (1024 bytes). */
export function toMonoFrame(
	gray,
	{ threshold = 128, invert = false, dither = false } = {},
) {
	const values = Float32Array.from(gray, (v) => (invert ? 255 - v : v));
	const frame = new Uint8Array(FRAME_BYTES);
	for (let y = 0; y < OLED_HEIGHT; y++) {
		for (let x = 0; x < OLED_WIDTH; x++) {
			const i = y * OLED_WIDTH + x;
			const v = values[i];
			const on = dither ? v >= 128 : v >= threshold;
			if (on) frame[i >> 3] |= 0x80 >> (x & 7);
			if (dither) {
				const err = v - (on ? 255 : 0);
				if (x + 1 < OLED_WIDTH) values[i + 1] += (err * 7) / 16;
				if (y + 1 < OLED_HEIGHT) {
					if (x > 0) values[i + OLED_WIDTH - 1] += (err * 3) / 16;
					values[i + OLED_WIDTH] += (err * 5) / 16;
					if (x + 1 < OLED_WIDTH) values[i + OLED_WIDTH + 1] += err / 16;
				}
			}
		}
	}
	return frame;
}

export function isPixelOn(frame, x, y) {
	return (frame[(y * OLED_WIDTH + x) >> 3] & (0x80 >> (x & 7))) !== 0;
}

// ------------------------------------------------------------ encoding

export function packBitsEncode(data) {
	const out = [];
	let i = 0;
	const n = data.length;
	while (i < n) {
		let run = 1;
		while (i + run < n && run < 128 && data[i + run] === data[i]) run++;
		if (run >= 2) {
			out.push(257 - run, data[i]);
			i += run;
			continue;
		}
		const start = i;
		i++;
		while (i < n && i - start < 128) {
			if (i + 1 < n && data[i] === data[i + 1]) break;
			i++;
		}
		out.push(i - start - 1);
		for (let k = start; k < i; k++) out.push(data[k]);
	}
	return Uint8Array.from(out);
}

/** XORs one packed frame onto `image` in place (mirror of the firmware). */
export function applyPackedFrame(packed, image) {
	let i = 0;
	let out = 0;
	while (out < FRAME_BYTES && i < packed.length) {
		const c = packed[i++];
		if (c < 128) {
			const n = c + 1;
			if (n > packed.length - i || out + n > FRAME_BYTES) return false;
			for (let k = 0; k < n; k++) image[out++] ^= packed[i++];
		} else if (c > 128) {
			const n = 257 - c;
			if (i >= packed.length || out + n > FRAME_BYTES) return false;
			const v = packed[i++];
			for (let k = 0; k < n; k++) image[out + k] ^= v;
			out += n;
		}
	}
	return out === FRAME_BYTES;
}

/**
 * Mono frames -> stored blob.
 * frames: [{ bits: Uint8Array(1024), delay }]
 */
export function encodeAnimation(frames) {
	const records = [];
	let previous = new Uint8Array(FRAME_BYTES);
	let total = 0;
	frames.forEach(({ bits, delay }) => {
		const delta = new Uint8Array(FRAME_BYTES);
		for (let i = 0; i < FRAME_BYTES; i++) delta[i] = bits[i] ^ previous[i];
		const packed = packBitsEncode(delta);
		const d = Math.min(65535, Math.max(1, Math.round(delay)));
		const record = new Uint8Array(4 + packed.length);
		record[0] = d & 0xff;
		record[1] = d >> 8;
		record[2] = packed.length & 0xff;
		record[3] = packed.length >> 8;
		record.set(packed, 4);
		records.push(record);
		total += record.length;
		previous = bits;
	});
	const blob = new Uint8Array(total);
	let o = 0;
	records.forEach((r) => {
		blob.set(r, o);
		o += r.length;
	});
	return blob;
}

/** Stored blob -> [{ bits, delay }] (used to check what will be uploaded). */
export function decodeAnimation(blob) {
	const frames = [];
	const image = new Uint8Array(FRAME_BYTES);
	let o = 0;
	while (o + 4 <= blob.length) {
		const delay = blob[o] | (blob[o + 1] << 8);
		const size = blob[o + 2] | (blob[o + 3] << 8);
		o += 4;
		if (size === 0 || o + size > blob.length) return null;
		if (!applyPackedFrame(blob.subarray(o, o + size), image)) return null;
		o += size;
		frames.push({ bits: image.slice(), delay });
	}
	return o === blob.length ? frames : null;
}

let crcTable = null;
export function crc32(data) {
	if (!crcTable) {
		crcTable = new Uint32Array(256);
		for (let n = 0; n < 256; n++) {
			let c = n;
			for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
			crcTable[n] = c >>> 0;
		}
	}
	let crc = 0xffffffff;
	for (let i = 0; i < data.length; i++)
		crc = crcTable[(crc ^ data[i]) & 0xff] ^ (crc >>> 8);
	return (crc ^ 0xffffffff) >>> 0;
}

export function toBase64(bytes) {
	let binary = '';
	for (let i = 0; i < bytes.length; i++)
		binary += String.fromCharCode(bytes[i]);
	return btoa(binary);
}

/** Truncates a UTF-8 string to fit `maxBytes` without splitting a character. */
export function truncateUtf8(text, maxBytes) {
	const encoder = new TextEncoder();
	let result = '';
	for (const ch of text) {
		if (encoder.encode(result + ch).length > maxBytes) break;
		result += ch;
	}
	return result;
}

/** GIF file -> everything the page needs to preview and upload it. */
export function convertGif(decoded, options) {
	const frames = decoded.frames.map(({ rgba, delay }) => ({
		bits: toMonoFrame(toOledGray(rgba, decoded.width, decoded.height), options),
		delay,
	}));
	const blob = encodeAnimation(frames);
	const totalMs = frames.reduce((sum, f) => sum + f.delay, 0);
	return { frames, blob, totalMs, crc: crc32(blob) };
}
