// アセットの参照を調べる。実行: node Bolv.io/tools/AuditAssets.mjs [--json]
// 候補の表示だけを行い、ファイルは削除しない。
import fs from 'node:fs';
import path from 'node:path';
import {execFileSync} from 'node:child_process';
import {fileURLToPath} from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..');
const assetRoot = path.join(root, 'Bolv.io/Game/Assets');

function walk(directory, excluded = new Set())
{
	return fs.readdirSync(directory, {withFileTypes : true}).flatMap(entry => {
		if (excluded.has(entry.name) || entry.isSymbolicLink())
			return [];
		const file = path.join(directory, entry.name);
		return entry.isDirectory() ? walk(file, excluded) : [ file ];
	});
}

const assets = walk(assetRoot);
const excluded = new Set([ 'ExEngine', 'DirectXTK', 'x64', 'Debug', 'Release', '.vs', 'Assets' ]);
const sourceFiles = [ 'Bolv.io/Game', 'Bolv.io/k2Engine', 'Bolv.io/k2EngineLow', 'Bolv.io/tools' ]
                        .flatMap(directory => walk(path.join(root, directory), excluded))
                        .filter(file => /\.(cpp|h|fx|mjs|ps1|bat|rc)$/i.test(file));
sourceFiles.push(...walk(path.join(assetRoot, 'shader')).filter(file => /\.(fx|h)$/i.test(file)));

// 保管中の作業が使用する素材も、削除候補から除外する。
const stashes = execFileSync('git', [ 'stash', 'list', '--format=%H' ], {cwd : root, encoding : 'utf8'})
                    .trim()
                    .split('\n')
                    .filter(Boolean);
const pending = stashes
                    .map(id => execFileSync('git', [ 'stash', 'show', '--include-untracked', '-p', id ], {
	                         cwd : root,
	                         encoding : 'utf8',
	                         maxBuffer : 32 * 1024 * 1024,
                         }))
                    .join('\n');
const sourceText =
    (sourceFiles.map(file => fs.readFileSync(file).toString('latin1')).join('\n') + pending).toLowerCase();
const retained = new Map();
const relative = file => path.relative(root, file).replaceAll('\\', '/');
for (const asset of assets)
{
	const name = path.basename(asset).toLowerCase();
	const rel = relative(asset);
	if (rel.includes('/shader/') || rel.includes('/preset/'))
		retained.set(asset, 'エンジン共通素材');
	else if (/\.(max|png)$/i.test(asset))
		retained.set(asset, '編集・再生成用の制作元');
	else if (rel.includes('/boss/'))
		retained.set(asset, 'ボスモデル生成ツールの出力');
	else if (sourceText.includes(name))
		retained.set(asset, 'コード・生成ツール・保管中の作業から参照');
}

// TKMローダーは、ground.bmp等の材質名の拡張子をddsへ置換して読み込む。
// 記録された名前をそのまま探すだけでは、実際に使うDDSを見落とす。
let changed = true;
while (changed)
{
	changed = false;
	for (const asset of [...retained.keys()].filter(file => /\.tkm$/i.test(file)))
	{
		const binaryText = fs.readFileSync(asset).toString('latin1').toLowerCase();
		for (const texture of assets.filter(file => /\.dds$/i.test(file)))
		{
			if (retained.has(texture))
				continue;
			const stem = path.basename(texture, path.extname(texture)).toLowerCase();
			if ([ '.dds', '.bmp', '.png', '.tga', '.jpg' ].some(extension => binaryText.includes(stem + extension)))
			{
				retained.set(texture, relative(asset) + 'の材質から参照');
				changed = true;
			}
		}
	}
}

const candidates =
    assets.filter(file => !retained.has(file)).map(file => ({
	                                                   path : relative(file),
	                                                   bytes : fs.statSync(file).size,
	                                                   reason : 'コード・モデル材質・保管中の作業に参照がない',
                                                   }));
const report = {
	assetCount : assets.length,
	retainedCount : retained.size,
	candidateBytes : candidates.reduce((sum, item) => sum + item.bytes, 0),
	candidates,
};
if (process.argv.includes('--json'))
	console.log(JSON.stringify(report, null, 2));
else
{
	for (const item of candidates)
		console.log(`${item.path} (${item.bytes} bytes)`);
	console.log(`${report.assetCount}素材中${report.retainedCount}素材を保持。削除候補${candidates.length}件。`);
}
