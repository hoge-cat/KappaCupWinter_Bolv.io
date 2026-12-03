// Defenderと同じスパイク形状を、プレイヤー用の大きさ・材質で出力する。
// 実行: node Bolv.io/tools/GenerateTrapperModel.mjs
import fs from 'node:fs/promises';
const source = new URL('../Game/Assets/modelData/boss/DefenderTrap.tkm', import.meta.url);
const output = new URL('../Game/Assets/modelData/tank/Trap.tkm', import.meta.url);
const boss = await fs.readFile(source);
const previous = await fs.readFile(output);
if (boss[0] !== 100 || boss.readUInt16LE(2) !== 1 || boss.readUInt32LE(4) !== 1 || previous[0] !== 100 ||
    previous.readUInt32LE(4) !== 1)
{
	throw Error('Unexpected trap model format');
}
// 元の青い材質を残し、ボスの黄色い材質を持ち込まない。
const materialLength = previous.readUInt32LE(16);
const material = previous.subarray(20, 20 + materialLength);
const length = Buffer.alloc(4);
length.writeUInt32LE(material.length);
const oldLength = boss.readUInt32LE(16);
const model =
    Buffer.concat([ boss.subarray(0, 16), length, material, Buffer.from([ 0 ]), boss.subarray(21 + oldLength) ]);
let vertexOffset = 16;
for (let i = 0; i < 5; ++i)
{
	const size = model.readUInt32LE(vertexOffset);
	vertexOffset += 4 + (size ? size + 1 : 0);
}
// ボス用の外半径14を、既存の衝突半径12に揃える。レベルによる拡大は描画側で適用する。
const scale = 12 / 14;
const vertexCount = model.readUInt32LE(8);
for (let i = 0; i < vertexCount; ++i)
{
	for (let axis = 0; axis < 3; ++axis)
	{
		const offset = vertexOffset + i * 56 + axis * 4;
		model.writeFloatLE(model.readFloatLE(offset) * scale, offset);
	}
}
await fs.writeFile(output, model);
console.log('Generated player spike trap: radius 12, original material, 60 triangles');
