// Defenderの形状をTKM形式へ出力する。実行: node Bolv.io/tools/GenerateDefenderModels.mjs
import fs from 'node:fs/promises';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
const directory = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../Game/Assets/modelData/boss');

function prism(polygon, height)
{
	const faces = [], top = polygon.map(([ x, z ]) => [x, height / 2, z]),
	      bottom = polygon.map(([ x, z ]) => [x, -height / 2, z]);
	for (let i = 1; i < polygon.length - 1; i++)
	{
		faces.push([ top[0], top[i + 1], top[i] ], [ bottom[0], bottom[i], bottom[i + 1] ]);
	}
	for (let i = 0; i < polygon.length; i++)
	{
		let j = (i + 1) % polygon.length;
		faces.push([ bottom[i], top[i], top[j] ], [ bottom[i], top[j], bottom[j] ]);
	}
	return faces;
}

function circle(sides, radius)
{
	return Array.from({length : sides}, (_, i) => {
		let a = -Math.PI / 2 + i * 2 * Math.PI / sides;
		return [ Math.cos(a) * radius, Math.sin(a) * radius ];
	});
}

// +Zを発射方向とする丸い砲身。先端に肉厚と奥行きのある砲口を設ける。
// 前後半径を揃えると円柱、先端を広げるとトラップ用の円錐台になる。
function cannonTube(backRadius, frontRadius, backZ, frontZ, sides = 20,
                    profile = [ [ backRadius, backZ ], [ frontRadius, frontZ ] ])
{
	const faces = [], wall = Math.min(3, frontRadius * 0.25), depth = Math.min(14, (frontZ - backZ) * 0.35);
	const ring = (radius, z) => Array.from({length : sides}, (_, i) => {
		const a = 2 * Math.PI * i / sides;
		return [ Math.cos(a) * radius, Math.sin(a) * radius, z ];
	});
	const outer = profile.map(([ radius, z ]) => ring(radius, z));
	const back = outer[0], front = outer[outer.length - 1];
	const innerFront = ring(frontRadius - wall, frontZ), innerBack = ring(frontRadius - wall, frontZ - depth);
	for (let i = 0; i < sides; i++)
	{
		const j = (i + 1) % sides;
		for (let section = 0; section < outer.length - 1; section++)
		{
			const a = outer[section], b = outer[section + 1];
			faces.push([ a[i], a[j], b[j] ], [ a[i], b[j], b[i] ]);
		}
		faces.push([ front[i], front[j], innerFront[j] ], [ front[i], innerFront[j], innerFront[i] ]);
		faces.push([ innerFront[i], innerFront[j], innerBack[j] ], [ innerFront[i], innerBack[j], innerBack[i] ]);
		faces.push([ [ 0, 0, frontZ - depth ], innerBack[i], innerBack[j] ]);
		faces.push([ [ 0, 0, backZ ], back[j], back[i] ]);
	}
	return faces;
}

// 正二十面体の各面を外側へ張り出した三角錐にし、閉じたスパイク球を作る。
function spikeBall()
{
	const phi = (1 + Math.sqrt(5)) / 2, points = [];
	for (const a of [-1, 1])
		for (const b of [-1, 1])
			points.push([ 0, a, b * phi ], [ a, b * phi, 0 ], [ b * phi, 0, a ]);
	const unit = p => {
		const length = Math.hypot(...p);
		return p.map(v => v / length);
	};
	const vertices = points.map(p => unit(p).map(v => v * 8)), faces = [];
	let shortest = Infinity;
	for (let i = 0; i < 12; i++)
		for (let j = i + 1; j < 12; j++)
			shortest = Math.min(shortest, Math.hypot(...points[i].map((v, k) => v - points[j][k])));
	const edge = (i, j) => Math.abs(Math.hypot(...points[i].map((v, k) => v - points[j][k])) - shortest) < 1e-5;
	for (let i = 0; i < 12; i++)
		for (let j = i + 1; j < 12; j++)
			for (let k = j + 1; k < 12; k++)
			{
				if (!edge(i, j) || !edge(j, k) || !edge(k, i))
					continue;
				let a = vertices[i], b = vertices[j], c = vertices[k];
				const ab = b.map((v, n) => v - a[n]), ac = c.map((v, n) => v - a[n]);
				const normal =
				    [ ab[1] * ac[2] - ab[2] * ac[1], ab[2] * ac[0] - ab[0] * ac[2], ab[0] * ac[1] - ab[1] * ac[0] ];
				const center = a.map((v, n) => (v + b[n] + c[n]) / 3);
				if (normal.reduce((sum, v, n) => sum + v * center[n], 0) < 0)
					[b, c] = [ c, b ];
				const tip = unit(center).map(v => v * 14);
				faces.push([ a, b, tip ], [ b, c, tip ], [ c, a, tip ]);
			}
	if (faces.length !== 60)
		throw Error('Invalid spike ball topology');
	return faces;
}

function model(faces, texture)
{
	const parts = [], header = Buffer.alloc(16);
	header[0] = 100;
	header[1] = 1;
	header.writeUInt16LE(1, 2);
	header.writeUInt32LE(1, 4);
	header.writeUInt32LE(faces.length * 3, 8);
	header[12] = 2;
	parts.push(header);
	for (const name of [texture, '', '', '', ''])
	{
		let bytes = Buffer.from(name), length = Buffer.alloc(4);
		length.writeUInt32LE(bytes.length);
		parts.push(length);
		if (bytes.length)
			parts.push(bytes, Buffer.from([ 0 ]));
	}
	for (const face of faces)
		for (const [index, p] of face.entries())
		{
			let b = Buffer.alloc(56);
			[...p, 0, 0, 0, ...[[ 0, 0 ], [ 1, 0 ], [ 0, 1 ]][index], 0, 0, 0, 0].forEach((v, i) =>
			                                                                                  b.writeFloatLE(v, i * 4));
			for (let i = 0; i < 4; i++)
				b.writeInt16LE(-1, 48 + i * 2);
			parts.push(b);
		}
	const indices = Buffer.alloc(4 + faces.length * 6);
	indices.writeUInt32LE(faces.length);
	for (let i = 0; i < faces.length * 3; i++)
		indices.writeUInt16LE(i + 1, 4 + i * 2);
	parts.push(indices);
	return Buffer.concat(parts);
}

function texture(color)
{
	let b = Buffer.alloc(132);
	b.write('DDS ');
	for (const [o, v] of [[ 4, 124 ], [ 8, 0x100f ], [ 12, 1 ], [ 16, 1 ], [ 20, 4 ], [ 76, 32 ], [ 80, 0x41 ],
	                      [ 88, 32 ], [ 92, 255 ], [ 96, 65280 ], [ 100, 16711680 ], [ 104, 4278190080 ],
	                      [ 108, 4096 ]])
		b.writeUInt32LE(v >>> 0, o);
	b.set([...color, 255 ], 128);
	return b;
}

if (process.argv[2] === '--skimmer')
{
	const tankDirectory = path.join(directory, '../tank');
	const barrel = await fs.readFile(path.join(tankDirectory, 'TankBarrel.tkm'));
	const oldLength = barrel.readUInt32LE(16);
	if (barrel[0] !== 100 || barrel.readUInt16LE(2) !== 1 || barrel.readUInt32LE(4) !== 1 ||
	    barrel.toString('utf8', 20, 20 + oldLength) !== 'TankBarrel_Albedo.DDS')
		throw Error('Unexpected Skimmer barrel source');
	const texture = Buffer.from('TankBody_Albedo.DDS\0');
	const length = Buffer.alloc(4);
	length.writeUInt32LE(texture.length - 1);
	await fs.writeFile(path.join(tankDirectory, 'SkimmerShellBarrel.tkm'),
	                   Buffer.concat([barrel.subarray(0, 16), length, texture, barrel.subarray(21 + oldLength)]));
	process.exit(0);
}

if (process.argv[2] === '--spike')
{
	const points = 24;
	const profile = [[-12, 0.89], [-6, 1], [6, 1], [12, 0.89]];
	const rings = profile.map(([height, scale]) =>
		Array.from({length: points}, (_, i) => {
			const angle = 2 * Math.PI * i / points;
			const radius = (i % 2 === 0 ? 41 : 31) * scale;
			return [Math.cos(angle) * radius, Math.sin(angle) * radius, height];
		}));
	const faces = [];
	for (let i = 0; i < points; ++i)
	{
		const next = (i + 1) % points;
		for (let layer = 0; layer < rings.length - 1; ++layer)
		{
			const [lower, upper] = [rings[layer], rings[layer + 1]];
			faces.push([lower[i], lower[next], upper[next]], [lower[i], upper[next], upper[i]]);
		}
		const top = rings[rings.length - 1];
		faces.push([[0, 0, -12], rings[0][next], rings[0][i]], [[0, 0, 12], top[i], top[next]]);
	}
	await fs.writeFile(path.join(directory, '../tank/TankSpikeShell.tkm'), model(faces, 'TankSmasherShell_Albedo.DDS'));
	console.log('Generated Spike shell');
	process.exit(0);
}

if (process.argv[2] === '--rocketeer')
{
	const settings = await fs.readFile(path.join(directory, '../../../TankStatsFormula.h'), 'utf8');
	const tip = Number(settings.match(/ROCKETEER_MUZZLE\s*=\s*([0-9.]+)f/)[1]);
	const profile = [[22, 16], [14.0, tip - 7], [16.5, tip]];
	const barrel = cannonTube(22, 16.5, 16, tip, 48, profile)
	    .map(face => face.map(([x, y, z]) => [x, z, -y]));
	await fs.writeFile(path.join(directory, '../tank/TankRocketeerBarrel.tkm'), model(barrel, 'TankBarrel_Albedo.DDS'));
	const nozzleTip = Number(settings.match(/ROCKETEER_NOZZLE_TIP\s*=\s*([0-9.]+)f/)[1]);
	const nozzle = cannonTube(3, 4.2, 3.5, nozzleTip, 24)
	    .map(face => face.map(([x, y, z]) => [x, z, -y]));
	await fs.writeFile(path.join(directory, '../tank/RocketeerNozzle.tkm'), model(nozzle, 'TankBody_Albedo.DDS'));
	process.exit(0);
}

if (process.argv[2] === '--annihilator')
{
	const tankDirectory = path.join(directory, '../tank');
	const settings = await fs.readFile(path.join(directory, '../../../TankStatsFormula.h'), 'utf8');
	const dimension = name => Number(settings.match(new RegExp(name + '\\s*=\\s*([0-9.]+)f'))[1]);
	const length = dimension('ANNIHILATOR_BARREL_LENGTH');
	const setback = dimension('ANNIHILATOR_BARREL_SETBACK');
	const root = 20 * length - setback, tip = 50 * length - setback;
	const sides = 64, stacks = 32, radius = 30;
	const barrel = prism(circle(sides, 10 * dimension('ANNIHILATOR_BARREL_WIDTH')), tip - root)
	    .map(face => face.map(([x, y, z]) => [x, y + (tip + root) * 0.5, z]));

	// 球体の分割数を増やし、円筒との交差線がポリゴンの角で折れないようにする。
	const rings = Array.from({length: stacks - 1}, (_, i) => {
		const latitude = Math.PI * ((i + 1) / stacks - 0.5);
		return circle(sides, radius * Math.cos(latitude))
		    .map(([x, y]) => [x, y, radius * Math.sin(latitude)]);
	});
	const body = [];
	for (let i = 0; i < sides; ++i)
	{
		const j = (i + 1) % sides;
		body.push([[0, 0, -radius], rings[0][j], rings[0][i]]);
		for (let r = 0; r + 1 < rings.length; ++r)
		{
			const a = rings[r], b = rings[r + 1];
			body.push([a[i], a[j], b[j]], [a[i], b[j], b[i]]);
		}
		const last = rings[rings.length - 1];
		body.push([[0, 0, radius], last[i], last[j]]);
	}
	await fs.writeFile(path.join(tankDirectory, 'TankAnnihilatorBody.tkm'), model(body, 'TankBody_Albedo.DDS'));
	await fs.writeFile(path.join(tankDirectory, 'TankAnnihilatorBarrel.tkm'), model(barrel, 'TankBarrel_Albedo.DDS'));
	console.log('Generated high-resolution Annihilator body and barrel');
	process.exit(0);
}

await fs.mkdir(directory, {recursive : true});
const turret = prism(circle(20, 26), 20);
const barrel = cannonTube(11, 11, 0, 54);
// 根元は円柱、先端は外側へ開く円錐台。境目のリングを共有し、内部に蓋を作らない。
const launcherProfile = [ [ 22, -20 ], [ 22, 38 ], [ 42, 85 ] ];
const specifications = [
	[ 'DefenderBody', prism(circle(3, 150), 96), 'DefenderRed.DDS' ], [ 'DefenderTurret', turret, 'DefenderGray.DDS' ],
	[ 'DefenderBarrel', barrel, 'DefenderGray.DDS' ],
	[ 'DefenderLauncher', cannonTube(22, 42, -20, 85, 20, launcherProfile), 'DefenderGray.DDS' ],
	[ 'DefenderTrap', spikeBall(), 'DefenderAmmo.DDS' ]
];
for (const [name, faces, tex] of specifications)
	await fs.writeFile(path.join(directory, name + '.tkm'), model(faces, tex));
for (const [name, color] of [[ 'DefenderRed', [ 241, 78, 84 ] ], [ 'DefenderGray', [ 145, 151, 159 ] ],
                             [ 'DefenderAmmo', [ 255, 232, 105 ] ]])
	await fs.writeFile(path.join(directory, name + '.DDS'), texture(color));
// 通常弾は既存の球体を使い、材質を黄色へ差し替える。
for (const [name, source] of [[ 'DefenderBullet', 'Bullet' ]])
{
	let b = await fs.readFile(path.join(directory, '../tank/' + source + '.tkm'));
	if (b[0] !== 100 || b.readUInt32LE(4) !== 1)
		throw Error('Unexpected projectile model');
	let old = b.readUInt32LE(16), text = Buffer.from('DefenderAmmo.DDS'), length = Buffer.alloc(4);
	length.writeUInt32LE(text.length);
	await fs.writeFile(
	    path.join(directory, name + '.tkm'),
	    Buffer.concat([ b.subarray(0, 16), length, text, Buffer.from([ 0 ]), b.subarray(20 + (old ? old + 1 : 0)) ]));
}
console.log('Generated Defender body, turrets, launchers and yellow ammunition');
