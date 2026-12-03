# プロジェクト整理の記録

対象ブランチ: `feature/project-cleanup`。整理前のmain: `9d42a910`。

## コード

- ゲーム側C++ 130ファイルをサンプルに近いタブ幅4・CRLFの書式へ統一。
- クラスと関数の宣言に日本語のsummary説明を追加。
- 大きな罫線、過剰な空行、不自然な式の改行を整理。
- C++の行数は 28,173 → 18,514行（説明コメントを含む）。
- 文字列・演算子を区別したトークン比較で、コメントと空白以外のコードが一致することを確認。
- 自作シェーダー3件、モデル・画像生成ツール3件も整形。
- 元のUTF-8／Shift_JIS、BOMの有無を維持。自動生成リソース・エンジン・外部ライブラリ・Sampleは対象外。

## ソリューション

- ゲームの表示名をBolv.ioへ変更。プロジェクトファイル名と依存関係は維持。
- 設定・ポーズ、モデル、シェーダー、制作元、開発ツール、資料のフィルターを整理。
- コンパイル対象77件、ヘッダー54件、リソース1件、素材・資料等150件を重複なく登録。
- エンジンと外部ライブラリは既存のソリューションフォルダーに維持。
- 不要な旧Game.rcとresource.hを削除。現在使用しているGame1.rcとresource1.hは保持。

## 削除した未使用素材

コード・生成ツール・エンジン・TKM材質・保管中の作業を確認した15件、合計 15,224,250 bytes。
詳細はAssetAudit.jsonを参照。

| パス（Game/Assets以下） | bytes |
| --- | ---: |
| `animData/idle.tka` | 430424 |
| `animData/jump.tka` | 77624 |
| `animData/run.tka` | 176408 |
| `animData/walk.tka` | 261080 |
| `modelData/bg.tkm` | 3850364 |
| `modelData/building.DDS` | 176 |
| `modelData/tank/EnemyTrap.tkm` | 853 |
| `modelData/tank/EnemyTrap_Albedo.DDS` | 437720 |
| `modelData/tank/Tank_Basic.tkm` | 12670 |
| `modelData/unityChan.fbx` | 1090048 |
| `modelData/unityChan.tkm` | 482710 |
| `modelData/unityChan.tks` | 15081 |
| `modelData/utc_all2.DDS` | 5592560 |
| `modelData/utc_nomal.DDS` | 1398276 |
| `modelData/utc_spec.DDS` | 1398256 |

エンジン共通素材と.max・PNG等の制作元は保持。TKMが記録したbmp/png名をddsへ変換して読み込む依存も確認済み。

## 保管中の作業

進化・トラップモデル作業18ファイルは、元のstash `1f175479b9018e31ea744f348fcdd13eddf6ae28` と進化用ブランチに保持。今回の整形へ未確認機能を混ぜていない。
復元時はコードの整形差分を考慮して統合する。古いDPI修正のstashも変更していない。

## 確認

- トークン比較・文字コード・CRLF: 成功。
- アセット再監査: 未使用候補0件。
- ソリューション項目と実ファイルの照合: 282項目の一致・重複なし・実ファイル存在を確認。
- Debug/x64ビルド: 成功（最終状態）。
- ゲーム内の表示・音・操作: ユーザー確認済み。

## 対象ソース一覧

- `Game/AudioManager.cpp`
- `Game/AudioManager.h`
- `Game/Background.cpp`
- `Game/Background.h`
- `Game/Bullet.cpp`
- `Game/Bullet.h`
- `Game/BulletImpact.cpp`
- `Game/BulletImpact.h`
- `Game/BulletRenderer.cpp`
- `Game/BulletRenderer.h`
- `Game/ClearResultUI.cpp`
- `Game/ClearResultUI.h`
- `Game/CollisionGrid.cpp`
- `Game/CollisionGrid.h`
- `Game/DefenderBoss.cpp`
- `Game/DefenderBoss.h`
- `Game/Enemy.cpp`
- `Game/Enemy.h`
- `Game/EnemyBullet.cpp`
- `Game/EnemyBullet.h`
- `Game/EnemyBulletRenderer.cpp`
- `Game/EnemyBulletRenderer.h`
- `Game/EnemyContact.cpp`
- `Game/EnemyContact.h`
- `Game/EnemyEvolution.cpp`
- `Game/EnemyEvolution.h`
- `Game/EnemyMovement.cpp`
- `Game/EnemyMovement.h`
- `Game/EnemyRenderer.cpp`
- `Game/EnemyRenderer.h`
- `Game/EnemySpawner.cpp`
- `Game/EnemySpawner.h`
- `Game/EnemyStats.cpp`
- `Game/EnemyStats.h`
- `Game/EnemyTargeting.cpp`
- `Game/EnemyTargeting.h`
- `Game/EnemyWeapon.cpp`
- `Game/EnemyWeapon.h`
- `Game/Game.cpp`
- `Game/Game.h`
- `Game/GameCamera.cpp`
- `Game/GameCamera.h`
- `Game/GameOverUI.cpp`
- `Game/GameOverUI.h`
- `Game/GameSettings.cpp`
- `Game/GameSettings.h`
- `Game/InGameUI.h`
- `Game/LoadingScreen.cpp`
- `Game/LoadingScreen.h`
- `Game/MuzzleSmoke.cpp`
- `Game/MuzzleSmoke.h`
- `Game/PauseUI.cpp`
- `Game/PauseUI.h`
- `Game/Player.cpp`
- `Game/Player.h`
- `Game/PlayerContact.cpp`
- `Game/PlayerContact.h`
- `Game/PlayerEvolution.cpp`
- `Game/PlayerEvolution.h`
- `Game/PlayerEvolutionUI.cpp`
- `Game/PlayerEvolutionUI.h`
- `Game/PlayerGrowthEffect.cpp`
- `Game/PlayerGrowthEffect.h`
- `Game/PlayerHUD.cpp`
- `Game/PlayerHUD.h`
- `Game/PlayerHealth.cpp`
- `Game/PlayerHealth.h`
- `Game/PlayerProgress.cpp`
- `Game/PlayerProgress.h`
- `Game/PlayerScore.cpp`
- `Game/PlayerScore.h`
- `Game/PlayerStats.cpp`
- `Game/PlayerStats.h`
- `Game/PlayerUpgradeUI.cpp`
- `Game/PlayerUpgradeUI.h`
- `Game/RetryController.cpp`
- `Game/RetryController.h`
- `Game/SettingsUI.cpp`
- `Game/SettingsUI.h`
- `Game/ShapeBox.cpp`
- `Game/ShapeBox.h`
- `Game/ShapeBoxRenderer.cpp`
- `Game/ShapeBoxRenderer.h`
- `Game/ShapeSpawner.cpp`
- `Game/ShapeSpawner.h`
- `Game/StageWall.cpp`
- `Game/StageWall.h`
- `Game/TankStatsFormula.cpp`
- `Game/TankStatsFormula.h`
- `Game/TankVisual.cpp`
- `Game/TankVisual.h`
- `Game/TankVisualAssassin.cpp`
- `Game/TankVisualBasic.cpp`
- `Game/TankVisualFlankGuard.cpp`
- `Game/TankVisualHunter.cpp`
- `Game/TankVisualMachineGun.cpp`
- `Game/TankVisualQuadTank.cpp`
- `Game/TankVisualSmasher.cpp`
- `Game/TankVisualSniper.cpp`
- `Game/TankVisualSprayer.cpp`
- `Game/TankVisualTrapper.cpp`
- `Game/TankVisualTripleShot.cpp`
- `Game/TankVisualTwin.cpp`
- `Game/TankVisualTwinFlank.cpp`
- `Game/TankWeapon.cpp`
- `Game/TankWeapon.h`
- `Game/TankWeaponAssassin.cpp`
- `Game/TankWeaponBasic.cpp`
- `Game/TankWeaponFlankGuard.cpp`
- `Game/TankWeaponHunter.cpp`
- `Game/TankWeaponMachineGun.cpp`
- `Game/TankWeaponQuadTank.cpp`
- `Game/TankWeaponSniper.cpp`
- `Game/TankWeaponTrapper.cpp`
- `Game/TankWeaponTripleShot.cpp`
- `Game/TankWeaponTwin.cpp`
- `Game/TankWeaponTwinFlank.cpp`
- `Game/TitleUI.cpp`
- `Game/TitleUI.h`
- `Game/Trap.cpp`
- `Game/Trap.h`
- `Game/TrapRenderer.cpp`
- `Game/TrapRenderer.h`
- `Game/WorldHealthBarRenderer.cpp`
- `Game/WorldHealthBarRenderer.h`
- `Game/main.cpp`
- `Game/stdafx.cpp`
- `Game/stdafx.h`
- `Game/system/system.cpp`
- `Game/system/system.h`
