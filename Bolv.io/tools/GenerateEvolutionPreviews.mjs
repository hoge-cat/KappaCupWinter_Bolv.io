// ゲームと同じTKMを真上から投影し、進化カード用の透過DDSを生成する。
// 実行: node Bolv.io/tools/GenerateEvolutionPreviews.mjs [OctoTankなどの戦車名]
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';

const game = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../Game');
const output = path.join(game, 'Assets/sprite/evolution');
const size = 512, finalSize = 256;
const cache = new Map();
const source = name => fs.readFileSync(path.join(game, name), 'utf8');
const number = (file, name) => {
	const match = source(file).match(new RegExp(name + '\\s*=\\s*(-?[0-9.]+)f'));
	if (!match)
		throw new Error('寸法が見つからない: ' + name);
	return Number(match[1]);
};

// TkmFile.cppと同じ順序で、材質名・頂点・1始まりの三角形インデックスを読む。
function loadModel(name)
{
	if (cache.has(name))
		return cache.get(name);
	const directory = (name === 'ShapeBox' || name === 'NecromancerSpawner') ? 'shape' : 'tank';
	const data = fs.readFileSync(path.join(game, 'Assets/modelData', directory, name + '.tkm'));
	let offset = 4;
	const meshes = [];
	for (let part = 0; part < data.readUInt16LE(2); ++part)
	{
		const materials = data.readUInt32LE(offset), count = data.readUInt32LE(offset + 4);
		const indexSize = data[offset + 8];
		offset += 12;
		if (indexSize !== 2 && indexSize !== 4)
			throw new Error('未対応のインデックス');
		for (let material = 0; material < materials; ++material)
			for (let texture = 0; texture < 5; ++texture)
			{
				const length = data.readUInt32LE(offset);
				offset += 4 + (length ? length + 1 : 0);
			}
		const vertices = [];
		for (let i = 0; i < count; ++i, offset += 56)
			vertices.push([ 0, 4, 8 ].map(component => data.readFloatLE(offset + component)));
		const faces = [];
		for (let material = 0; material < materials; ++material)
		{
			const triangles = data.readUInt32LE(offset);
			offset += 4;
			for (let i = 0; i < triangles; ++i)
			{
				const face = [];
				for (let j = 0; j < 3; ++j, offset += indexSize)
				{
					const index = (indexSize === 2 ? data.readUInt16LE(offset) : data.readUInt32LE(offset)) - 1;
					if (!vertices[index])
						throw new Error('頂点番号が範囲外: ' + name);
					face.push(index);
				}
				faces.push(face);
			}
		}
		meshes.push({vertices, faces});
	}
	if (offset !== data.length)
		throw new Error('TKMの読み取りサイズ不一致: ' + name);
	cache.set(name, meshes);
	return meshes;
}

const largeWidth = number('SprayerShotPattern.h', 'LARGE_BARREL_WIDTH');
const largeLength = number('SprayerShotPattern.h', 'LARGE_BARREL_LENGTH');
const barrel = (angle = 0, side = 0, width = 1, length = 1, model = 'TankBarrel', forward = 0, height = width, drop = 0) =>
    ({angle, side, width, length, model, forward, height, drop});
// ゲーム側の砲身寸法を読み、カードと実際のモデルを一致させる。
const twinPattern = name => {
	const names = {triplet: 'Triplet', penta: 'PentaShot', spread: 'SpreadShot', octo: 'OctoTank', tripleTwin: 'TripleTwin'};
	const text = source('Tank' + names[name] + '.cpp');
	const body = text.match(new RegExp('static const Barrel ' + name + '\\[\\] = \\{([\\s\\S]*?)\\};'));
	if (!body)
		throw new Error('砲身配置が見つからない: ' + name);
	return [...body[1].matchAll(/\{([^{}]+)\}/g)].map(match => {
		const values = match[1].split(',').map(value => Number(value.trim().replace(/f$/, '')));
		return barrel(values[0], values[1], values[3], values[2]);
	});
};
const coaxialPattern = name => {
	const body = source('Tank' + name + '.cpp').match(new RegExp('Barrel ' + name + 'Barrels\\[\\] = \\{([\\s\\S]*?)\\};'));
	if (!body)
		throw new Error('砲身配置が見つからない: ' + name);
	const barrels = [...body[1].matchAll(/\{([^{}]+)\}/g)].map(match => {
		const [width, length] = match[1].split(',').map(value => Number(value.trim().replace(/f$/, '')));
		return barrel(0, 0, width, length);
	});
	if (name === "Streamliner")
	{
		for (let i = 0; i + 1 < barrels.length; ++i)
		{
			const tip = 50 * barrels[i].length;
			const previousTip = 50 * barrels[i + 1].length;
			barrels[i].length = (tip - previousTip) / 30;
			barrels[i].forward = tip - 50 * barrels[i].length;
		}
	}
	return barrels.reverse();
};
const gunnerBarrels = pattern => [...source('GunnerSettings.h').match(new RegExp('Barrel ' + pattern + '\\[\\] = \\{([\\s\\S]*?)\\};'))[1].matchAll(/\{([^{}]+)\}/g)]
    .map(match => {
	    const [offset, width, length] = match[1].split(',').map(value => Number(value.trim().replace(/f$/, '')));
	    return barrel(0, offset, width, length);
    });
const trapperBarrel = angle => barrel(angle, 0, number('TrapperSettings.h', 'LAUNCHER_WIDTH'),
    number('TrapperSettings.h', 'LAUNCHER_LENGTH'), 'TankTrapperBarrel', number('TrapperSettings.h', 'LAUNCHER_OFFSET'));
const pairedBarrels = (file, name, angles) => angles.flatMap(angle =>
    [-1, 1].map(side => barrel(angle, side * number(file, name))));
const models = {
	Gunner : gunnerBarrels('BARRELS'),
	AutoGunner : gunnerBarrels('BARRELS'),
	GunnerTrapper : [...gunnerBarrels('TRAPPER_BARRELS'),
	    barrel(180, 0, number('GunnerSettings.h', 'REAR_LAUNCHER_WIDTH'),
	           number('GunnerSettings.h', 'REAR_LAUNCHER_LENGTH'), 'TankTrapperBarrel',
	           number('TrapperSettings.h', 'LAUNCHER_OFFSET'))],
	MegaTrapper : [ barrel(0, 0, number('TrapperSettings.h', 'MEGA_LAUNCHER_WIDTH'),
	                       number('TrapperSettings.h', 'MEGA_LAUNCHER_LENGTH'), 'TankTrapperBarrel',
	                       number('TrapperSettings.h', 'MEGA_LAUNCHER_OFFSET')) ],
	Basic : [ barrel() ],
	Twin : pairedBarrels('TankVisualTwin.cpp', 'TWIN_BARREL_OFFSET', [0]),
	Sniper : [ barrel(0, 0, number('TankVisualSniper.cpp', 'SNIPER_BARREL_WIDTH_SCALE'),
		              number('TankVisualSniper.cpp', 'SNIPER_BARREL_LENGTH_SCALE')) ],
	MachineGun : [ barrel(0, 0, largeWidth, number('SprayerShotPattern.h', 'MACHINE_GUN_BARREL_LENGTH'), 'TankMachineGunBarrel') ],
	TriAngle : [barrel(0, 0, number('TankStatsFormula.h', 'TRI_ANGLE_FRONT_WIDTH'), number('TankStatsFormula.h', 'TRI_ANGLE_FRONT_LENGTH')),
	    ...[-1, 1].map(side => barrel(side * number('TankStatsFormula.h', 'TRI_ANGLE_REAR_ANGLE'), 0,
	    number('TankStatsFormula.h', 'TRI_ANGLE_REAR_WIDTH'), number('TankStatsFormula.h', 'TRI_ANGLE_REAR_LENGTH')))],
	FlankGuard : [ barrel(), barrel(180, 0, 1, number('TankStatsFormula.h', 'FLANK_GUARD_REAR_LENGTH')) ],
	TripleShot : [0, -1, 1].map(side => barrel(side * number('TankVisualTripleShot.cpp', 'TRIPLE_SHOT_SIDE_ANGLE'))),
	QuadTank : [ 0, 90, 180, 270 ].map(angle => barrel(angle)),
	TwinFlank : pairedBarrels('TankVisualTwinFlank.cpp', 'TWIN_FLANK_BARREL_OFFSET', [0, 180]),
	Assassin : [ barrel(0, 0, number('TankVisualAssassin.cpp', 'ASSASSIN_BARREL_WIDTH_SCALE'),
		                number('TankVisualAssassin.cpp', 'ASSASSIN_BARREL_LENGTH_SCALE')) ],
	Hunter : ['OUTER', 'INNER'].map(part => barrel(0, 0,
	    number('TankVisualHunter.cpp', 'HUNTER_' + part + '_BARREL_WIDTH_SCALE'),
	    number('TankVisualHunter.cpp', 'HUNTER_' + part + '_BARREL_LENGTH_SCALE'))),
	Trapper : [ trapperBarrel(0) ],
	AutoTrapper : [trapperBarrel(0)],
	Overseer : [90, 270].map(angle => barrel(angle, 0,
	    number('TrapperSettings.h', 'DRONE_SPAWNER_WIDTH'), number('TrapperSettings.h', 'DRONE_SPAWNER_LENGTH'),
	    'TankMachineGunBarrel', number('TrapperSettings.h', 'DRONE_SPAWNER_OFFSET'),
	    number('TrapperSettings.h', 'DRONE_SPAWNER_WIDTH'))),
	Manager : [barrel(0, 0,
	    number('TrapperSettings.h', 'DRONE_SPAWNER_WIDTH'), number('TrapperSettings.h', 'DRONE_SPAWNER_LENGTH'),
	    'TankMachineGunBarrel', number('TrapperSettings.h', 'DRONE_SPAWNER_OFFSET'),
	    number('TrapperSettings.h', 'DRONE_SPAWNER_WIDTH'))],
	Factory : [barrel(0, 0, number('TrapperSettings.h', 'NECROMANCER_SIDE_WIDTH'),
	    number('TrapperSettings.h', 'FACTORY_SPAWNER_LENGTH'), 'BattleshipSpawner',
	    number('TrapperSettings.h', 'FACTORY_SPAWNER_OFFSET'), number('TrapperSettings.h', 'NECROMANCER_SIDE_HEIGHT'))],
	Battleship : [90, 270, 90, 270].map((angle, i) => barrel(angle,
	    number('TrapperSettings.h', 'BATTLESHIP_SPAWNER_SPACING') * (i === 0 || i === 3 ? -1 : 1),
	    number('TrapperSettings.h', 'BATTLESHIP_SPAWNER_WIDTH'), number('TrapperSettings.h', 'BATTLESHIP_SPAWNER_LENGTH'),
	    'BattleshipSpawner', number('TrapperSettings.h', 'BATTLESHIP_SPAWNER_OFFSET'),
	    number('TrapperSettings.h', 'BATTLESHIP_SPAWNER_HEIGHT'))),
	Necromancer : [90, 270].map(angle => barrel(angle, 0,
	    number('TrapperSettings.h', 'NECROMANCER_SIDE_WIDTH'), number('TrapperSettings.h', 'NECROMANCER_SIDE_LENGTH'),
	    'BattleshipSpawner', number('TrapperSettings.h', 'NECROMANCER_SIDE_OFFSET'),
	    number('TrapperSettings.h', 'NECROMANCER_SIDE_HEIGHT'))),
	Overlord : [45, 135, 225, 315].map(angle => barrel(angle, 0,
	    number('TrapperSettings.h', 'DRONE_SPAWNER_WIDTH'), number('TrapperSettings.h', 'DRONE_SPAWNER_LENGTH'),
	    'TankMachineGunBarrel', number('TrapperSettings.h', 'DRONE_SPAWNER_OFFSET'),
	    number('TrapperSettings.h', 'DRONE_SPAWNER_WIDTH'))),
	Overtrapper : [trapperBarrel(0), ...[1, 2].map(i => barrel(i * number('TrapperSettings.h', 'TRI_LAUNCHER_ANGLE'), 0,
	    number('TrapperSettings.h', 'DRONE_SPAWNER_WIDTH'), number('TrapperSettings.h', 'DRONE_SPAWNER_LENGTH'),
	    'TankMachineGunBarrel', number('TrapperSettings.h', 'DRONE_SPAWNER_OFFSET'),
	    number('TrapperSettings.h', 'DRONE_SPAWNER_WIDTH')))],
	TriTrapper : [0, 1, 2].map(index => trapperBarrel(index * number('TrapperSettings.h', 'TRI_LAUNCHER_ANGLE'))),
	Smasher : [],
	Spike : [],
	Landmine : [],
	AutoSmasher : [],
	Sprayer : [
		barrel(0, 0, largeWidth, largeLength, 'TankMachineGunBarrel'),
		barrel(0, 0, number('SprayerShotPattern.h', 'SMALL_BARREL_WIDTH'),
		       number('SprayerShotPattern.h', 'SMALL_BARREL_LENGTH'))
	],
	Triplet : twinPattern('triplet'),
	PentaShot : twinPattern('penta'),
	SpreadShot : twinPattern('spread'),
	OctoTank : twinPattern('octo'),
	TripleTwin : twinPattern('tripleTwin'),
	Predator : coaxialPattern("Predator"),
	Streamliner : coaxialPattern("Streamliner"),
	Stalker : [ barrel(180, 0, number('TankVisualAssassin.cpp', 'STALKER_BARREL_WIDTH'),
	                         number('TankVisualAssassin.cpp', 'STALKER_BARREL_LENGTH'),
	                         'TankMachineGunBarrel', -number('TankVisualAssassin.cpp', 'STALKER_BARREL_FORWARD')) ],
	Ranger : [ barrel(0, 0, number('TankVisualAssassin.cpp', 'ASSASSIN_BARREL_WIDTH_SCALE'),
	                     number('TankVisualAssassin.cpp', 'ASSASSIN_BARREL_LENGTH_SCALE')),
	           barrel(180, 0, number('RangerSettings.h', 'BASE_WIDTH'), number('RangerSettings.h', 'BASE_LENGTH'),
	                  'TankMachineGunBarrel', -number('RangerSettings.h', 'BASE_FORWARD')) ],
	Hybrid : [barrel(0, 0, number('TankStatsFormula.h', 'DESTROYER_BARREL_WIDTH')),
	    barrel(180, 0, number('TrapperSettings.h', 'DRONE_SPAWNER_WIDTH'),
	           number('TrapperSettings.h', 'DRONE_SPAWNER_LENGTH'), 'TankMachineGunBarrel',
	           number('TrapperSettings.h', 'DRONE_SPAWNER_OFFSET'), number('TrapperSettings.h', 'DRONE_SPAWNER_WIDTH'))],
	Rocketeer : [barrel(0, 0, 1, 1, 'TankRocketeerBarrel')],
	Skimmer : [barrel(0, 0, number('TankStatsFormula.h', 'SKIMMER_OUTER_WIDTH'), number('TankStatsFormula.h', 'SKIMMER_OUTER_LENGTH')),
	           barrel(0, 0, number('TankStatsFormula.h', 'SKIMMER_INNER_WIDTH'), number('TankStatsFormula.h', 'SKIMMER_INNER_LENGTH'))],
	Destroyer : [ barrel(0, 0, number('TankStatsFormula.h', 'DESTROYER_BARREL_WIDTH')) ],
	Auto3: [],
	Auto5: [],
	Annihilator : [barrel(0, 0, 1, 1, 'TankAnnihilatorBarrel')],
};

models.Booster = [...models.TriAngle, ...[-1, 1].map(side =>
	barrel(side * number('TankStatsFormula.h', 'BOOSTER_OUTER_REAR_ANGLE'), 0,
	       number('TankStatsFormula.h', 'BOOSTER_OUTER_REAR_WIDTH'), number('TankStatsFormula.h', 'BOOSTER_OUTER_REAR_LENGTH')))];

models.Fighter = [...models.TriAngle, ...[-1, 1].map(side =>
	barrel(side * number('TankStatsFormula.h', 'FIGHTER_SIDE_ANGLE'), 0,
	       number('TankStatsFormula.h', 'FIGHTER_SIDE_WIDTH'), number('TankStatsFormula.h', 'FIGHTER_SIDE_LENGTH')))];

function render(name, barrels)
{
	const pixels = Buffer.alloc(size * size * 4), depth = new Float32Array(size * size).fill(-Infinity);
	const edge = (a, b, x, y) => (b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0]);

	function draw(model, color, transform, sphere = false)
	{
		for (const mesh of loadModel(model))
		{
			const vertices = mesh.vertices.map(transform).map(([ x, y, z ]) => {
				// Z-upモデルを真上から見る。全候補を同じ縮尺で少し右へ傾ける。
				const viewFromRight = name === 'Necromancer' || name === 'Factory' || name === 'Battleship';
				const sine = name === 'Factory' ? .559 : viewFromRight ? -.559 : .342;
				const cosine = viewFromRight ? .829 : .940;
				const iconScale = (name === 'Auto3' || name === 'Auto5') ? 3.1 : name === 'Necromancer' || name === 'Factory' ? 2.5 : 3.0;
				return [ size / 2 + (x * sine + y * cosine) * iconScale, size / 2 + (x * cosine - y * sine) * iconScale, z ];
			});
			for (const face of mesh.faces)
			{
				const [a, b, c] = face.map(index => vertices[index]);
				const area = edge(a, b, c[0], c[1]);
				if (Math.abs(area) < .00001)
					continue;
				for (let y = Math.max(0, Math.floor(Math.min(a[1], b[1], c[1])));
				     y <= Math.min(size - 1, Math.ceil(Math.max(a[1], b[1], c[1]))); ++y)
					for (let x = Math.max(0, Math.floor(Math.min(a[0], b[0], c[0])));
					     x <= Math.min(size - 1, Math.ceil(Math.max(a[0], b[0], c[0]))); ++x)
					{
						const u = edge(b, c, x + .5, y + .5) / area, v = edge(c, a, x + .5, y + .5) / area,
						      w = 1 - u - v;
						if (Math.min(u, v, w) < -.00001)
							continue;
						const z = u * a[2] + v * b[2] + w * c[2], index = y * size + x;
						if (z < depth[index])
							continue;
						depth[index] = z;
						const light = sphere ? .73 + .27 * Math.max(0, Math.min(1, z / 30 + (size / 2 - x) / size * .4))
						                     : .82 + .18 * Math.max(0, Math.min(1, z / 16));
						pixels.set([...color.map(channel => Math.round(channel * light)), 255 ], index * 4);
					}
			}
		}
	}

	const identity = vertex => vertex;
	if (name === 'Smasher' || name === 'AutoSmasher')
		draw('TankSmasherShell', [ 90, 94, 96 ], identity);
	if (name === 'Landmine')
	{
		draw('TankSmasherShell', [90, 94, 96], identity);
		draw('TankSmasherShell', [90, 94, 96], ([x, y, z]) => [x * .866 - y * .5, x * .5 + y * .866, z]);
	}
	if (name === 'Spike')
		draw('TankSpikeShell', [ 90, 94, 96 ], identity);
	for (const part of barrels)
	{
		const angle = part.angle * Math.PI / 180, cosine = Math.cos(angle), sine = Math.sin(angle);
		draw(part.model, [ 165, 168, 170 ], ([ x, y, z ]) => {
			if (part.model === 'BattleshipSpawner')
				[x, y, z] = name === 'Battleship' ? [-x, z, y] : [x, -z, y];
			// 左右位置も砲身と一緒に回転する。固定軸へ足すと斜めのTwinが重なる。
			x = x * part.width + part.side;
			y = y * part.length + part.forward;
			return [ x * cosine + y * sine, y * cosine - x * sine, z * part.height - part.drop ];
		});
	}
	const squareBody = name === 'Necromancer' || name === 'Factory';
	const body = squareBody ? 'ShapeBox' : name === 'Annihilator' ? 'TankAnnihilatorBody' : 'TankBody';
	const bodyScale = squareBody ? number('TrapperSettings.h', 'NECROMANCER_BODY_SCALE') : 1;
	draw(body, [ 0, 187, 225 ], vertex => squareBody
	    ? [vertex[0] * bodyScale, (vertex[2] - 15) * bodyScale, vertex[1] * 1.7]
	    : vertex, true);
	if (name === 'Auto3' || name === 'Auto5')
	{
		const offset = number('TrapperSettings.h', 'AUTO3_TURRET_OFFSET');
		const height = number('TrapperSettings.h', 'AUTO3_TURRET_HEIGHT');
		const base = number('TrapperSettings.h', 'AUTO3_TURRET_BASE_SCALE');
		const width = number('TrapperSettings.h', 'AUTO3_BARREL_WIDTH');
		const length = number('TrapperSettings.h', 'AUTO3_BARREL_LENGTH');
		const count = name === 'Auto5' ? 5 : 3;
		for (let i = 0; i < count; ++i)
		{
			const angle = i * 2 * Math.PI / count;
			const sine = Math.sin(angle), cosine = Math.cos(angle);
			const transform = (x, y, z) => [x * cosine + y * sine, y * cosine - x * sine, z + height];
			draw('TankBarrel', [145, 148, 150], ([x, y, z]) => transform(x * width, offset + y * length, z * width));
			draw('TankBody', [158, 161, 163], ([x, y, z]) => transform(x * base, offset + y * base, z * base), true);
		}
	}
	if (name === 'AutoTrapper' || name === 'AutoGunner' || name === 'AutoSmasher')
	{
		const height = number('TrapperSettings.h', 'AUTO_TURRET_HEIGHT');
		const base = number('TrapperSettings.h', 'AUTO_TURRET_BASE_SCALE');
		const width = number('TrapperSettings.h', 'AUTO_TURRET_BARREL_WIDTH');
		const length = number('TrapperSettings.h', 'AUTO_TURRET_BARREL_LENGTH');
		const facing = name === 'AutoGunner' ? 1 : -1;
		draw('TankBarrel', [145, 148, 150], ([x, y, z]) => [facing * x * width, facing * y * length, z * width + height]);
		draw('../boss/DefenderTurret', [158, 161, 163], ([x, y, z]) => [x * base, z * base, y * base + height]);
	}
	// 背景色が変わっても輪郭が読めるよう、透過領域との境界だけに縁取りする。
	const outlined = Buffer.from(pixels);
	for (let y = 4; y < size - 4; ++y)
		for (let x = 4; x < size - 4; ++x)
		{
			const index = (y * size + x) * 4;
			if (pixels[index + 3])
				continue;
			let nearby = false;
			for (let dy = -3; dy <= 3 && !nearby; ++dy)
				for (let dx = -3; dx <= 3; ++dx)
					if (dx * dx + dy * dy <= 9 && pixels[((y + dy) * size + x + dx) * 4 + 3])
					{
						nearby = true;
						break;
					}
			if (nearby)
				outlined.set([ 68, 75, 78, 255 ], index);
		}
	const result = Buffer.alloc(128 + finalSize * finalSize * 4);
	result.write('DDS ');
	for (const [offset, value] of [[ 4, 124 ], [ 8, 0x100f ], [ 12, finalSize ], [ 16, finalSize ],
	                               [ 20, finalSize * 4 ], [ 76, 32 ], [ 80, 0x41 ], [ 88, 32 ], [ 92, 255 ],
	                               [ 96, 65280 ], [ 100, 16711680 ], [ 104, 4278190080 ], [ 108, 4096 ]])
		result.writeUInt32LE(value >>> 0, offset);
	for (let y = 0; y < finalSize; ++y)
		for (let x = 0; x < finalSize; ++x)
		{
			const sum = [ 0, 0, 0, 0 ];
			for (let dy = 0; dy < 2; ++dy)
				for (let dx = 0; dx < 2; ++dx)
				{
					const index = ((y * 2 + dy) * size + x * 2 + dx) * 4;
					for (let channel = 0; channel < 3; ++channel)
						sum[channel] += outlined[index + channel] * outlined[index + 3] / 255;
					sum[3] += outlined[index + 3];
				}
			const alpha = sum[3] / 4, index = 128 + (y * finalSize + x) * 4;
			result.set(
			    [...sum.slice(0, 3).map(channel => alpha ? Math.round(channel * 255 / sum[3]) : 0), Math.round(alpha) ],
			    index);
		}
	fs.writeFileSync(path.join(output, name + '.dds'), result);
}

// 名前を指定した場合は、その画像だけを生成する。
const requested = process.argv.slice(2);
for (const name of requested)
	if (!Object.hasOwn(models, name))
		throw new Error('未登録の戦車: ' + name);
const entries = Object.entries(models).filter(([name]) => !requested.length || requested.includes(name));
fs.mkdirSync(output, {recursive : true});
for (const [name, barrels] of entries)
	render(name, barrels);
console.log(entries.length + '種類の戦車上面プレビューを生成しました。');
