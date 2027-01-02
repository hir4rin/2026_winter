# ゲーム全体に必要な SE の一覧

2026/12/05 にコード(`PlaySE` を呼んでいる所・ステートのファイル)とステージ・UI のファイルから洗い出した。
✅ = 鳴っている / ⚠ = ファイルはあるが鳴らしていない / ⬜ = まだ無い。
優先: ★ = 無いと手応えが欠ける / ○ = あると良い / △ = 余裕があれば。
プレイヤーの候補の番号は `player_se_list.md`。

---

## 1. プレイヤー(残り)

今鳴っている物: 振り(CSV の swingSes: `AttackSwordAirSE`・`SkillAirSE`・`KickAirSE`・`ChargeSwing`・`ChargeWave`)、斬撃ヒット(`HitSlash`/重い攻撃は `HitBlood`)、足音・高速移動の足音、ジャンプ、着地、重い着地、壁キック、死亡、回復、低HPの心音、ガードされた・弾かれた。

| 優先 | SE | 鳴らす所 | 状態 |
|---|---|---|---|
| ★ | 被弾 | `PlayerStateHit`・`PlayerHitAirState`・`PlayerHitKirimomiState` | ⬜(`Player.cpp:528` の `PlayerHit` はコメントアウト) |
| ★ | 回避 | `PlayerStateDodge` | ⬜ |
| ★ | ジャスト回避(スローに入る音・抜ける音) | `PlayerStateJustDodge` | ⬜ |
| ★ | 溜め中(ループ)・溜め完了 | `PlayerStateCharge`(40F で完了) | ⬜ |
| ★ | 暗殺の突き刺し | `PlayerStateAssasin`・`PlayerStateAirAssasin` | ⬜ |
| ★ | 必殺技の発動・専用必殺技 | `PlayerStateUlt`(`UltAttackSE` はコメントアウト) | ⬜ |
| ★ | ガードブレイク・チャンス(崩した瞬間) | `PlayerStateGuardBreakChance` | ⬜ |
| ★ | 奪った武器: 斬撃を飛ばす・バズーカを撃つ | `PlayerStateWeaponUse` | ⬜ |
| ○ | 部位破壊のトドメ(突き刺し) | `PlayerStatePartBrokenKill` | ⬜ |
| ○ | ダッシュ攻撃の一閃(今は普通の振りの音なら) | `PlayerStateDashAttack` | 要確認 |
| ○ | 壁走り(足音を速く or 擦る音) | `PlayerStateWallRun` | ⬜ |
| ○ | 壁に張り付く | `PlayerStateWallStay` | ⬜ |
| ○ | 弾かれてのけぞる | `PlayerAttackParried` | `GuardParry` のみ |
| ○ | 強化中のループ(必殺ゲージが20秒で減る間) | `PlayerHUD`(U7 血の渦) | ⬜ |
| △ | 抜刀(登場演出・暗殺の前)・納刀(確殺/トドメの決め) | `PlayerStateStartMovie`・`PlayerStateBossFinisher` | ⬜ |
| △ | 衣擦れ(振り・ジャンプに重ねる) | 全体 | ⬜ |
| △ | 次の目的地を見る(RT)の入り・抜け | `LookNextFxUI` | ⬜ |

---

## 2. 敵(共通) — **今はガード以外ひとつも鳴っていない**

| 優先 | SE | 鳴らす所 |
|---|---|---|
| ★ | 攻撃の予備動作(光る・溜める。避けるきっかけ) | `EnemyAttackPre` |
| ★ | 倒れる・消える | `EnemyDie`・`EnemyVanish` |
| ★ | 吹き飛ぶ・叩きつけられて地面に落ちる | `EnemyKnockBack`・`EnemyKnockDown`・`EnemyHitDrop`・`EnemyAirFall` |
| ★ | 見つかった(気づかれた合図) | `EnemyCaution`→`EnemyChase` |
| ★ | ガードが割れた(ガードブレイク) | `EnemyGuardBreak` | 
| ○ | 足音(歩き・走り) | `EnemyPatrol`・`EnemyChase`・`EnemyBack` |
| ○ | 暗殺される側の声・倒れ込み | `EnemyAssasined`・`EnemyAirAssasined` |
| ○ | 武器を奪われる | `EnemyWeaponStolen` |
| ○ | 部位破壊のトドメで倒れる | `EnemyPartBrokenKilled` |
| △ | 声(掛け声・うめき・断末魔)。`ZakoVoice1/2` を読む行はあるがファイルが無い | 全体 |

## 3. 剣兵(EnemySwordman)

| 優先 | SE | 鳴らす所 |
|---|---|---|
| ★ | 剣の振り(横なぎ・突進 など技ごとに1〜2種) | `EnemyAttack` |
| ★ | 剣がプレイヤーに当たる(プレイヤーの被弾と兼ねてもよい) | 攻撃判定 |
| ○ | 突進の踏み込み | 突進(6) |

## 4. 銃兵(EnemyGunner)

| 優先 | SE | 鳴らす所 |
|---|---|---|
| ★ | 銃を撃つ | `EnemyGunnerWeapon` |
| ★ | 弾が飛ぶ・当たる(地面・壁に当たる音も) | 弾 |
| ○ | 構える・リロード | 予備動作 |

## 5. バズーカ兵(EnemyBazooka)

| 優先 | SE | 鳴らす所 |
|---|---|---|
| ★ | 発射 | `EnemyBazookaWeapon`(プレイヤーが奪って撃つ音と共用できる) |
| ★ | ミサイルの飛ぶ音(ループ) | `EnemyBazookaMissile` |
| ★ | 爆発 | `EnemyBazookaMissileCol` |
| ○ | 構える(予告) | 予備動作 |

## 6. ボス Kingmech

| 優先 | SE | 鳴らす所 |
|---|---|---|
| ★ | 登場(ボスのフェーズに入る・咆哮/起動音) | `BossAppearCamera`・`PhaseManager` |
| ★ | 重い足音・機械の駆動音 | 移動 |
| ★ | 横なぎ(Attack1)の振り | 0 |
| ★ | 踏みつけ(Attack3)の衝撃 | 2 |
| ★ | 地面パンチ: 叩きつけ＋とげ・炎が順に噴き出す | 3 |
| ★ | ダッシュアタック: 噴射・突進 | 4 |
| ★ | 火炎放射(回転しながら・ループ) | 5 |
| ★ | ミサイルの雨: 発射・飛ぶ・予告の円・着弾の爆発 | 6・`KingmechMissile`・`KingmechMissileTurn` |
| ★ | ガトリング: 回転・連射 | `KingmechGatling` |
| ★ | ガトリングを切り落とす・回る・投げる・爆発 | `BossPartThrow`(爆発は敵の爆発と共用可) |
| ★ | トドメ: 膝をつく・刀を伸ばす・跳ぶ・着地の斬り・真っ二つに割れる | `KingmechFinisher` |
| ○ | 斬ったときの金属の音(体が機械なので `HitSlash` に重ねる) | ボスへのヒット |
| ○ | 範囲攻撃(Attack2。残すなら) | 1 |
| ○ | ガトリングの補給(落ちてきて付く) | `KingmechGatlingSupply` |
| ○ | 怯み・大きく怯む | `EnemyHitLargeHit` |
| △ | `BossHadouVoice` など前のボスの声の行(ファイルが無い) | 消すか差し替え |

---

## 7. ステージ・ギミック

| 優先 | SE | 鳴らす所 |
|---|---|---|
| ★ | フェーズの扉が開く・閉まる | `Gate` |
| ★ | チェックポイントの起動(鬼火・紋が立つ) | `CheckpointManager`(CheckpointActivate)。仮の音を入れた(候補は `checkpoint_se.html`) |
| ★ | フェーズ開始・全滅(クリア) | `PhaseManager` |
| ○ | チェックポイントの待機(小さなループ) | CheckpointIdle |
| ○ | 列車: 走行音(ループ)・車輪の継ぎ目・火花・トンネルに入る/出る | `TrainOutside`・`TrainSparks`・`TunnelEnding` |
| ○ | 環境音: ステージ1(サイバーの街・風・ネオンのうなり) | `Stage` |
| ○ | エンディング・チュートリアルの締め | `EndingUI`・`TutorialFinale`・`PlayerStateEndingJump` |
| △ | `WallBreakSE`・`GameClearSE` など System の行(ファイルが無い) | 使うなら用意、使わないなら消す |

## 8. 演出

| 優先 | SE | 鳴らす所 |
|---|---|---|
| ★ | 血殺(KessatsuUI): 止まる瞬間の衝撃・文字が出る・白い爆発 | `KessatsuUI`・`SkillKessatuCamera` |
| ★ | 確殺・暗殺のマークが出る(押せる合図) | `AssasinTargetUI`・`PartBrokenKillUI`・`GuardBreakChanceUI` |
| ★ | 死亡演出: 彼岸花が咲く・筆の「死」・鬼火から復帰 | `PlayerStateDie` の後・`DeathUI` |
| ○ | 画面に血が付く | `ScreenBloodUI` |
| ○ | ロックオン・切り替え | `LockOnReticleUI` |
| ○ | 登場演出: カットの切り替え・着地(今は `HeavyLanding`) | `PlayerStartMovie*Camera` |
| ○ | フィニッシャー | `FinisherUI` |

## 9. UI・メニュー

| 優先 | SE | 鳴らす所 |
|---|---|---|
| ★ | カーソル移動 | `MenuUI`(ステージセレクト・ポーズ)・`TrainingMenuUI`・`CameraOptionScene` |
| ★ | 決定(10a 白く光って抜ける) | 同上 |
| ★ | キャンセル・戻る | 同上 |
| ★ | ポーズを開く・閉じる | `PauseUI` |
| ○ | 項目の値を左右で変える | `TrainingMenuUI`・カメラ設定 |
| ○ | ページ送り | `TutorialUI` |
| ○ | 選べない・ゲージが足りない(ブッ) | メニュー・スキル |
| ○ | スキルのゲージがたまった・必殺ゲージが満タン | `SkillButtonUI`・`PlayerHUD` |
| △ | 画像の切り替え(ステージセレクトの画像モード) | `MenuUI` |

## 10. タイトル・リザルト・ゲームオーバー

| 優先 | SE | 鳴らす所 |
|---|---|---|
| ★ | タイトル: ロゴを斬る(閃光) | `TitleFlashUI`・`TitleLogoUI` |
| ★ | PRESS ANY BUTTON を押した | `TitlePressUI` |
| ○ | タイトル: 血の垂れ・火の粉の環境音 | `TitleLogoUI`・`TitleEmberUI` |
| ★ | リザルト: 項目が1つずつ出る・数字が回る | `ResultUI` |
| ★ | リザルト: ランクの紋章が押される(SSS は特別に) | `ResultUI` |
| ○ | ゲームオーバー: 入り・選択(BGM は決まっている) | `GameOverScene` |

---

## まとめ

- **プレイヤー**: ★ 8種(被弾・回避・ジャスト回避・溜め・暗殺・必殺技・ガードブレイク・奪った武器)が残り。
- **敵**: ガードの音以外は全部無い。共通5種＋武器ごと(剣・銃・バズーカ)で ★ が約13種。
- **ボス Kingmech**: ★ 約11種(技ごと＋ガトリング＋トドメ)。
- **ステージ・演出・UI・タイトル・リザルト**: ★ 約17種。
- 合計 ★ だけで約50種。爆発・発射・足音・金属音は敵とボス・プレイヤーで共用すると減らせる。
- `SoundManager::Init` で読んでいる System/ZakoEnemy/BossEnemy の SE はファイルが無い(前のプロジェクトの名残)。差し替えるか消す。
