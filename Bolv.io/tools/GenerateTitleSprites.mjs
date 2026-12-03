// 円の距離からアルファを計算する、タイトル用の滑らかな円形マスク。
// 実行: node Bolv.io/tools/GenerateTitleSprites.mjs
import fs from 'node:fs/promises';
const size = 128, image = Buffer.alloc(128 + size * size * 4);
image.write('DDS ');
for (const [offset, value] of [[ 4, 124 ], [ 8, 0x100f ], [ 12, size ], [ 16, size ], [ 20, size * 4 ], [ 76, 32 ],
                               [ 80, 0x41 ], [ 88, 32 ], [ 92, 255 ], [ 96, 65280 ], [ 100, 16711680 ],
                               [ 104, 4278190080 ], [ 108, 4096 ]])
	image.writeUInt32LE(value >>> 0, offset);
for (let y = 0; y < size; y++)
	for (let x = 0; x < size; x++)
	{
		const offset = 128 + (y * size + x) * 4;
		const coverage = Math.max(0, Math.min(1, 62.5 - Math.hypot(x + 0.5 - size / 2, y + 0.5 - size / 2)));
		image.set([ 255, 255, 255, Math.round(coverage * 255) ], offset);
	}
await fs.writeFile(new URL('../Game/Assets/sprite/TitleCircle.dds', import.meta.url), image);
