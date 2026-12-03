// ゲーム側のC++を書式設定する。実行: node Bolv.io/tools/FormatGameCode.mjs [--check]
// エンジン・外部ライブラリ・サンプル・自動生成リソースは対象に含めない。
import fs from 'node:fs';
import path from 'node:path';
import {execFileSync} from 'node:child_process';
import {fileURLToPath} from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..');
const game = path.join(root, 'Bolv.io/Game');
const config = path.join(game, '.clang-format');
const check = process.argv.includes('--check');
const candidates = [
	process.env.CLANG_FORMAT,
	'C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/Llvm/x64/bin/clang-format.exe',
	'C:/Program Files/LLVM/bin/clang-format.exe',
].filter(Boolean);
const formatter = candidates.find(p => fs.existsSync(p)) ?? 'clang-format';

// 文字列・文字定数・演算子を区別し、コメントと空白以外が変わらないことを検証する。
export function codeTokens(source)
{
	const tokens = [];
	let i = 0;
	while (i < source.length)
	{
		const rest = source.slice(i);
		const ignored = /^(?:\s+|\/\/[^\r\n]*|\/\*[\s\S]*?\*\/)/.exec(rest);
		if (ignored)
		{
			i += ignored[0].length;
			continue;
		}
		const raw = /^(?:u8|u|U|L)?R"([^\s()\\]{0,16})\(/.exec(rest);
		if (raw)
		{
			const end = source.indexOf(')' + raw[1] + '"', i + raw[0].length);
			if (end < 0)
				throw new Error('閉じられていないraw文字列');
			const token = source.slice(i, end + raw[1].length + 2);
			tokens.push(token);
			i += token.length;
			continue;
		}
		const literal = /^(?:u8|u|U|L)?(?:"(?:\\[\s\S]|[^"\\])*"|'(?:\\[\s\S]|[^'\\])*')/.exec(rest);
		const word =
		    /^(?:[A-Za-z_$][\w$]*|(?:0[xX][\da-fA-F]+|(?:\d+\.?\d*|\.\d+)(?:[eEpP][+-]?\d+)?)[uUlLfF]*|<=>|>>=|<<=|->\*|\.\.\.|::|->|\+\+|--|&&|\|\||==|!=|<=|>=|\+=|-=|\*=|\/=|%=|&=|\|=|\^=|<<|>>|##|\S)/
		        .exec(rest);
		const token = literal?.[0] ?? word?.[0];
		if (!token)
			throw new Error('解析できない文字: ' + rest.slice(0, 20));
		tokens.push(token);
		i += token.length;
	}
	return tokens;
}

export function readSource(file)
{
	const bytes = fs.readFileSync(file);
	try
	{
		return {
			source : new TextDecoder('utf-8', {fatal : true}).decode(bytes),
			encoding : 'utf-8',
			bom : bytes.subarray(0, 3).equals(Buffer.from([ 239, 187, 191 ])),
		};
	}
	catch
	{
		return {
			source : new TextDecoder('shift_jis', {fatal : true}).decode(bytes),
			encoding : 'shift_jis',
			bom : false
		};
	}
}

export function writeSource(file, text, metadata)
{
	text = text.replace(/\r?\n/g, '\r\n');
	let bytes;
	if (metadata.encoding === 'shift_jis')
	{
		const script =
		    '[Console]::InputEncoding = [Text.UTF8Encoding]::new($false); ' +
		    '$text = [Console]::In.ReadToEnd(); ' +
		    '$encoding = [Text.Encoding]::GetEncoding(932, [Text.EncoderExceptionFallback]::new(), [Text.DecoderExceptionFallback]::new()); ' +
		    '[Console]::Out.Write([Convert]::ToBase64String($encoding.GetBytes($text)))';
		const result = execFileSync(
		    'powershell.exe', [ '-NoProfile', '-EncodedCommand', Buffer.from(script, 'utf16le').toString('base64') ], {
			    input : text,
			    encoding : 'utf8',
			    maxBuffer : 8 * 1024 * 1024,
		    });
		bytes = Buffer.from(result.trim(), 'base64');
		if (new TextDecoder('shift_jis').decode(bytes) !== text)
			throw new Error('文字コード変換で差分が発生: ' + file);
	}
	else
	{
		bytes = Buffer.from((metadata.bom ? '\uFEFF' : '') + text, 'utf8');
	}
	fs.writeFileSync(file, bytes);
}

// 実装の動作を変えず、大きな区切り線と余分な空行だけを取り除く。
function cleanComments(source)
{
	return source.replace(/^[ \t]*\/\/\s*[=-]{5,}\s*\r?\n/gm, '')
	    .replace(/(\/\/[^\r\n]*\r?\n)(?:[ \t]*\r?\n)+(?=[ \t]*\/\/)/g, '$1')
	    .replace(/\r?\n[ \t]*\/\/\s*\r?\n(?=[ \t]*\/\/)/g, '\n');
}

export function formatSource(source, file)
{
	const formatted = execFileSync(formatter, [ '--style=file:' + config, '--assume-filename=' + file ], {
		input : cleanComments(source),
		encoding : 'utf8',
		maxBuffer : 8 * 1024 * 1024,
	});
	if (JSON.stringify(codeTokens(source)) !== JSON.stringify(codeTokens(formatted)))
	{
		throw new Error('コードのトークンが変化したため書き込みを中止: ' + file);
	}
	return formatted;
}

if (path.resolve(process.argv[1] ?? '') === fileURLToPath(import.meta.url))
{
	const files = execFileSync('git', [ 'ls-files', 'Bolv.io/Game' ], {cwd : root, encoding : 'utf8'})
	                  .trim()
	                  .split('\n')
	                  .filter(p => /\.(cpp|h)$/.test(p) && !p.includes('/Assets/') && !/\/resource\d*\.h$/.test(p));
	let changed = 0;
	for (const relative of files)
	{
		const file = path.join(root, relative);
		const metadata = readSource(file);
		const result = formatSource(metadata.source, file);
		if (metadata.source.replace(/\r?\n/g, '\n') === result.replace(/\r?\n/g, '\n'))
			continue;
		++changed;
		if (!check)
			writeSource(file, result, metadata);
	}
	console.log(`${files.length}ファイルを検証、${changed}ファイル${check ? 'に書式差分' : 'を整形'}。`);
	if (check && changed)
		process.exitCode = 1;
}
