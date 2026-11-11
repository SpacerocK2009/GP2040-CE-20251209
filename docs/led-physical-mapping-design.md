# 鬼紅闘匣（BLOODLORD）物理LEDマッピング 調査結果と設計方針（案）

- 作業ブランチ: `feature/physical-led-mapping`（`main` 848d5f82 から分岐、未コミット・未push）
- ステータス: 調査完了・設計案。実装はまだ行っていない。

---

## 1. 調査結果

### 1.1 LED出力パイプライン（現状）

```
setup():  ledButtonMap(indexB1..A2) × ledsPerButton → PixelMatrix（論理LED番号 0..）
          ledCount = ボタンLED + PLED(4) + Turbo(1) + caseRGBCount
process() 10ms周期（Core1 / GP2040Aux）:
  AnimationStation.Animate()      → RGB frame[100]（エフェクト描画）
  ApplyBrightness()               → uint32_t frame[100]（輝度適用）
  PLED / Turbo を index 指定で上書き
  Case RGB: ambientLightCustom / ambientLightLinkage（Grid Gradient中は無効）
  neopico.SetFrame(frame); neopico.Show()  → 先頭から ledCount 個を送信
```

**重要な性質**: 全エフェクト（Grid Gradient、押下フェード、ケースLED、PLED、Turbo）は
「論理LED番号 0〜99」の空間だけで描画しており、物理配線を一切知らない。
物理番号＝論理番号という前提は最後の `neopico.Show()` だけにある。

### 1.2 LED数上限・物理番号依存箇所

| 箇所 | 内容 | 120個化での問題 |
|---|---|---|
| `NeoPico::frame[100]` / `NeoPicoLEDAddon::frame[100]` | 固定100 | 120個は入らない |
| `AnimationStation::frame[100]`, `linkageFrame[100]` | 固定100 | 論理空間のままなら問題なし |
| `Animation::Animate(RGB (&)[100])` 全エフェクト | 固定100 | 同上 |
| `NeoPico::Show()` | `numPixels` 回 `frame[i]` を読む。`numPixels` の上限チェック無し | ledCount>100で**範囲外読み出し** |
| `ambientLightLinkage()` | `caseRGBIndex + caseRGBCount` の上限チェック無し | 設定次第で**範囲外書き込み** |
| PLED / Turbo index | 0〜99 チェックあり | 物理番号では指定不可 |
| GridGradient `pos < 100` チェック | あり | 論理空間なら問題なし |
| `chaseLightIndex` 等 | `uint8_t` | 論理空間なら問題なし |

### 1.3 設定保存

- protobuf（nanopb）を Flash 32KB 領域へ保存（`EEPROM_SIZE_BYTES 0x8000`、`static_assert` で上限検査）。
- 新規フィールド追加は**後方互換**（旧FWは未知フィールドを無視）。フィールド番号を変えなければ既存設定は引き継がれる。
- バックアップ手段は既に2系統ある:
  - Web「Backup」ページ（`getLedOptions` 等のセクション別JSON）
  - `/api/getConfig` / `/api/setConfig`（Config全体のJSON。新フィールドも自動で含まれる）

### 1.4 Web設定画面

- `www/src/Pages/LEDConfigPage.jsx`（1040行）に Grid Gradient 独自UIあり。
- LED関連API: `/api/getLedOptions`, `/api/setLedOptions`（POST上限16KB、JSON化は問題なし）。
- 実機LEDを一時点灯させるAPIは**存在しない**（新設が必要）。

### 1.5 タイミング（入力性能への影響）

- LEDアドオンは **Core1** で動作。Core1 には P5General 等の `processAux()` も同居。
- `NeoPico::Show()` は `pio_sm_put_blocking` で1個ずつ送信 → 1 LED ≒ 30µs **CPUを占有**。
  - 現状 約70個 ≒ 2.1ms / 10ms周期
  - 120個 ≒ 3.6ms / 10ms周期（Core1 の占有が約1.7倍）
- 入力処理（Core0）には直接影響しないが、Core1 で動く P5General 認証処理等の応答余裕が減る。
  → **DMA送信化**（CPU占有ほぼ0）を推奨。

### 1.6 調査中に見つけた既存の不具合・懸念（今回あわせて修正を提案）

1. **Grid Gradient 速度が保存時に 0〜4 にクランプされる**（`webconfig.cpp setLedOptions`）。
   列挙は10段階（0〜9）・UIも0〜9なのに、Webから保存すると速度6〜10が速度5になる。
2. **ケースLED方向インデックスの意味がドキュメントと実装で食い違い**。
   proto/CUSTOMIZATIONS.md は「caseRGBIndex からの相対値」、実装は絶対番号として
   `[caseRGBIndex, caseRGBIndex+count)` に入るものだけ採用。現在の設定値で実際どちらで運用しているか要確認。
3. **GridGradient のフェードタイマーのキー混在**: ボタンは `pixel.index`、レバー/ケース/プリセットBは
   LED位置番号をキーに同じ static map（`times`/`hitColor`）を共有 → 番号が重なると押下フェードが干渉しうる。
4. 上記 1.2 の範囲外アクセス2件（`Show()` と `ambientLightLinkage()`）。

---

## 2. 推奨設計：「論理→物理 変換レイヤ」を出力直前に追加

### 2.1 基本方針

```
[既存のまま] エフェクト群 → 論理フレーム frame[100]（輝度適用済み uint32）
                              │
[新規]               物理マップ physMap[p] = 論理番号 or OFF（p = 0..物理LED数-1）
                              │  physFrame[p] = (OFF) ? 0 : frame[physMap[p]]
                              ▼
[改修] NeoPico（バッファ上限 256、DMA送信）→ 120個のテープ
```

- 既存演出（Grid Gradient、押下演出、ケースLED、PLED、Turbo、アンビエント）は**一切変更不要**。
  論理配置（ledButtonMap / ledsPerButton / caseRGBIndex 等）はいまの設定値をそのまま使う。
- 1つの論理LEDを**複数の物理LEDへ複製**できる（例: 論理0 → 物理0〜5 = ボタンA）。
- 割り当てのない物理LED（ボタン間の6〜14など）は**常時消灯**。
- マップ無効時は恒等写像＝現行と完全に同じ挙動（安全なフォールバック）。
- 変換コストは 120回の配列参照のみ（数µs）。

**不採用案**: 論理LED空間自体を120個に拡張し、全エフェクトを物理番号で描き直す案。
全エフェクト・ケースLED処理・ledsPerButton均一前提の改修が必要で、既存演出を壊すリスクが大きいため不採用。

### 2.2 設定データ（proto 追加案）

```proto
message LEDOptions {
    ...既存フィールド（変更なし）...
    optional bool   physicalMapEnabled = 40;
    optional uint32 physicalLedCount   = 41;               // 0..256
    optional bytes  physicalMap        = 42 [(nanopb).max_size = 256]; // 1byte=論理番号, 0xFF=消灯
}
```

- 約260バイト増。Flash 32KB に対し十分小さい（ビルド時 `static_assert` で確認）。
- 読み込み時の正規化: `physicalLedCount` を 0..256 にクランプ、`physicalMap` の長さ不足分は消灯扱い、
  論理番号が 100 以上 or 論理LED数以上なら消灯扱い。
- 既存設定は無変更で引き継がれ、`physicalMapEnabled=false`（既定）なら従来通り動作。

### 2.3 実機確認用 テスト点灯API（Webconfigモード専用・非保存）

`POST /api/ledTest`（新設）:

| mode | 内容 |
|---|---|
| `off` | テスト終了、通常表示へ戻る |
| `single` / `range` | 指定物理番号（範囲）だけを低輝度で点灯、他は消灯 |
| `ruler` | 物理番号の目盛り表示（10の倍数=赤、5の倍数=緑、他=暗い白など）でテープ上の番号を数えやすく |
| `preview` | 保存前の編集中マップを実機に一時反映（論理演出をそのまま流す） |

- 輝度は固定の低輝度（最大値の上限を設ける）。
- **一定時間（例: 30秒）操作がなければ自動解除**。設定は保存しない。
- Core0（Webサーバ）→ Core1（LED）は単純な volatile 構造体で受け渡し（ロック不要の単方向）。

### 2.4 Web設定画面（新ページ「LED物理マッピング」）

- 有効/無効トグル、物理LED数入力。
- **論理スロット一覧**: 現在のLED設定から自動生成（例: `B1-1`, `B1-2`, …, `PLED1`, `Turbo`, `Case 1..n`）。色分け表示。
- **物理テープ表示**: 0〜N-1 のセルを20個ずつ折り返して番号付きで表示。
  ドラッグで範囲選択 → 論理スロットを割当／「消灯」。セルは割当先の色で塗る。
- **実機連動**: 選択中の範囲を実機で点灯、ルーラー表示、編集中マップのプレビュー。
- **補助機能**: 恒等マップへリセット、マップのみのJSONエクスポート/インポート、
  未割当の論理スロットや範囲外値の警告表示。
- 保存は既存 `/api/setLedOptions` に統合（Backupページにも自動で含まれる）。

### 2.5 安全対策

- 物理LED数・マップ値・caseRGB範囲・PLED/Turbo index をすべてファームウェア側でクランプ（UI側でも検証）。
- 範囲外アクセス2件を修正。
- DMA化で Core1 の占有時間を削減（120個でも現状より軽くなる見込み）。
- 低輝度運用: 現行の `brightnessMaximum` をそのまま適用。消灯LEDも WS2812B ECO は待機電流があるため、
  総電流は実測で確認する（USBバスパワー500mA想定時の目安を一緒に確認したい）。

---

## 3. 進め方（案）

| 段階 | 内容 | 実機書き込み |
|---|---|---|
| P0 | 現行 `main` をそのままビルドしベースライン確認（Config サイズ等） | なし |
| P1 | ファームウェア: proto追加、変換レイヤ、NeoPicoバッファ拡張、範囲外修正、既存バグ修正。マップ無効時は現行と同一動作 | なし |
| P2 | テスト点灯API | なし |
| P3 | Web UI 新ページ | なし |
| P4 | NeoPico DMA送信化（Core1 占有時間を計測して比較） | なし |
| P5 | ビルド成果物を提出 → **ユーザー許可のうえ**、バックアップ取得後に書き込み → 仮設置テープで配置を相談しながら決定 | 許可後のみ |

### バックアップ／復元手順（書き込み前に必須）

1. Web設定画面「Backup」ページで全セクションをエクスポート。
2. ブラウザで `http://192.168.7.1/api/getConfig` を開き、表示されたJSONを保存（Config全体）。
3. 現在動作中のファームウェア `.uf2` を保管。
4. 問題時は旧 `.uf2` を書き戻せば、新フィールドは無視され従来設定のまま起動する。

---

## 3.5 提供設定（gp2040ce_backup_20261111074925213.gp2040）の分析

### 現在のLED関連設定

| 項目 | 値 | 意味 |
|---|---|---|
| dataPin | 28 | LEDデータ線 GPIO28 |
| ledFormat | 0 | GRB |
| ledLayout | 0 | BUTTON_LAYOUT_STICK（Rainbow/Chase の並び順にのみ影響。Grid Gradient プリセットBでは未使用） |
| ledsPerButton | 2 | 1ボタン = 論理LED 2個 |
| brightnessMaximum / Steps | 60 / 5 | 低輝度運用 |
| caseRGBType | 1 | **LINKED**（ボタン演出をケースへ複製。Grid Gradient 中は無効でGrid側がケースを描画） |
| caseRGBIndex / Count | 30 / 40 | ケースLED = 論理 30〜69 |
| gridGradientPreset | 1 | プリセットB（7x4 固定配置） |
| gridGradientSpeed | 1 | 速度2 |
| PLED / Turbo | -1 | 未使用 |

**合計 論理LED 70個（0〜69）** で、「約70個」と一致します。現在の配線は物理番号＝論理番号です。

### 現在の論理LED番号表（＝現在の物理配線順）

ボタン番号 k の論理LEDは `2k, 2k+1`（ledsPerButton=2）。

| 論理 | ボタン | 論理 | ボタン | 論理 | ボタン |
|---|---|---|---|---|---|
| 0-1 | R3 | 10-11 | L2 | 20-21 | A2（S1と共有点灯） |
| 2-3 | L3 | 12-13 | L1 | 22-23 | レバー右 |
| 4-5 | B1 | 14-15 | R1 | 24-25 | レバー下 |
| 6-7 | B2 | 16-17 | B4 | 26-27 | レバー左 |
| 8-9 | R2 | 18-19 | B3 | 28-29 | レバー上 |

| 論理 | ケースLED（Grid Gradient 時） |
|---|---|
| 30-33 | レバー右で点灯 |
| 34-37 | レバー下で点灯 |
| 38-41 | レバー左で点灯 |
| 42-45 | レバー上で点灯 |
| 46-69 | 常時 gridCaseNormalColor（反応なし、24個） |

- マッピングされている15ボタンは、Grid Gradient プリセットBの固定配置15セルと完全に一致しています（S1/S2/A1 は未割当。S1押下時は A2 のLEDが光る独自仕様）。
- ケースの方向インデックスは**絶対番号**で設定されており、実装（絶対番号扱い）と一致しています。proto のコメントと CUSTOMIZATIONS.md の「相対値」という記述の方が誤りなので、記述を修正します。

### 設定ファイルに含まれていない情報

このファイルは Backup ページのセクション別エクスポートです。次の **AnimationOptions** は含まれていません。

- `baseAnimationIndex`（現在のアニメーション。Grid Gradient=5 と推定）
- `brightness`（現在の輝度段）
- アンビエント効果の設定、`buttonPressColorCooldownTimeInMs`（押下フェード時間）

ファームウェアを更新してもこれらの値は保持されるので、移行に支障はありません。ただし完全なバックアップのために `/api/getConfig` のJSONもあると安心です。
`ledTheme` 内の `buttonPressColorCooldownTimeInMs` が色の形式（`#000000`）になっているのは Backup ページ側の表記上の癖で、実際の値ではありません。

### 現在は不要と思われる設定（残っていても害はない）

- `ledTheme` / `customTheme`: すべて黒で `hasCustomTheme=0`。Custom Theme アニメーション専用なので未使用。
- `gridLeverNormalColor` / `gridLeverPressColor`: プリセットA専用。プリセットBでは未使用。
- `pledIndex*` / `turboLed*`: 未使用（-1）。
- `caseRGBType=LINKED`: Grid Gradient 以外のアニメーションに切り替えたときだけ有効。

**方針**: これらは削除せずそのまま残します。物理マップは論理番号 0〜69 を参照するだけなので、既存設定の値は一切書き換えずに移行できます。

### 追加で見つけた安全上の問題

- `ledButtonMap` の番号に欠番や重複がある（例: 0〜13 と 20）と、`positions->at()` が範囲外になってファームウェアが停止します。現在の設定は 0〜14 が連番なので問題ありませんが、今回あわせて防御処理を入れます。

---

## 3.6 確定した仕様（2026-11-11 ご回答より）

- 新テープは**1本**。並び順は従来と同じ（ボタン → レバー → ケース）。ボタン間などに**不規則な数の消灯LED**が入る。
- 1ボタン内の物理LEDは**すべて同色**（論理LED 1個 → 物理LED 複数）。
- 電源は**USB給電のみ**。→ 総電流を抑えるため、低輝度運用（brightnessMaximum 60）を前提に維持する。点灯LED数が増える分の電流目安は、実機で輝度を確認しながら決める。

このため、論理番号（0〜69）とその並び順は変えません。物理マップは「論理LEDを順に並べ、間に消灯LEDを挟む」形になります。Web UI でもこの使い方を基本の編集手順にします（例: 各論理グループの物理LED数と、その前に挟む消灯数を入力する方式）。

## 3.7 P1 実装内容（ファームウェア、マップ無効時は従来と同一動作）

| ファイル | 変更 |
|---|---|
| `proto/config.proto` | `LEDOptions` に `physicalMapEnabled`(40) / `physicalLedCount`(41) / `physicalMap`(42, bytes 最大256) を追加。ケース方向インデックスのコメントを「絶対番号」に訂正 |
| `src/config_utils.cpp` | 新フィールドの既定値（無効 / 0個） |
| `lib/NeoPico` | バッファを 256 個に拡張（`NEOPICO_MAX_PIXELS`）。`Setup` で個数をクランプ。`SetFrame(frame, count)` で範囲外コピーを防止 |
| `headers/addons/neopicoleds.h` | `LOGICAL_LED_MAX`(100) / `PHYSICAL_MAP_OFF`(0xFF)、物理マップ用バッファ |
| `src/addons/neopicoleds.cpp` | 出力直前の物理変換 `outputFrame()`、マップ正規化 `setupPhysicalMap()`、ledCount を100に制限、linkage の範囲外書き込みとゼロ除算を修正、caseRGBIndex≥100 を無視、ledButtonMap の欠番・範囲外で停止しないよう修正、ledsPerButton=0 を防止 |
| `src/webconfig.cpp` | `getLedOptions` / `setLedOptions` に `physicalMapEnabled` / `physicalLedCount` / `physicalMap`（-1=消灯）を追加。キーが無い場合は変更しない（旧バックアップで消えない）。Grid Gradient 速度のクランプを 0〜9 に修正 |

### P1 ビルド確認（Haute42COSMOX 設定、pico-sdk 2.1.1、Release、実機未書き込み）

| | 改修前 main (848d5f82) | P1 |
|---|---|---|
| ビルド | 成功 | 成功（新規警告なし） |
| text (Flash) | 1,277,460 B | 1,279,836 B (+2.4KB) |
| bss (静的RAM) | 127,308 B | 127,576 B (+268B) ※アドオン本体はヒープ確保で +約1.9KB |
| Config_size (保存上限 32KB) | 20,563 B | 20,833 B |

実機での動作確認はまだしていない（P5 で許可後に実施）。

## 3.8 P2 テスト点灯API / P3 Web画面

### ファームウェア（P2）

| 項目 | 内容 |
|---|---|
| `POST /api/ledTest` | `mode`: `off` / `range`（指定範囲だけ点灯）/ `ruler`（10個ごと赤・5個ごと緑・他は暗い白）/ `preview`（編集中マップで現在の演出を表示＋選択範囲を白で強調） |
| 安全策 | 輝度は固定の低輝度（15%、ルーラーの白は3%）。`timeoutMs`（既定15秒、最大60秒）以内に次の指示がなければ自動終了。保存は一切しない |
| 終了時 | テストで点灯した最大範囲をいったん全消灯してから、通常のLED数に戻す（WS2812は最後の色を保持するため） |
| コア間通信 | Webサーバ（Core0）→ LED（Core1）は、書き込み中を示すシーケンス番号付きの共有構造体（ロック不要）で受け渡す。Core1 はスタックを使わずにメンバ領域へコピーする |
| `POST /api/setLedPhysicalMap` | 物理マップの3項目だけを保存する専用API（他のLED設定に触れない） |

### Web画面（P3）: 「構成設定 → LED物理マッピング」（`/led-physical-map`）

- 行はテープの並び順（ボタン15個 → レバー4方向 → ケースの方向ブロック4つ → ケース残り24個）。
  各行で「前の消灯数」と「物理LED数」を入力する。ケースのブロックは「分割」「次と結合」で細かく調整できる。
- 物理テープの図: 0〜N-1 を20個ずつ表示し、割り当て先の色で塗る。消灯LEDは斜線で表示し、10の倍数は太字にする。
  点灯セルをクリックすると、対応する行を選択する。
- 実機で確認: 停止 / 選択行 / 1個ずつ（−/+ またはセルのクリックで移動）/ 番号ルーラー / プレビュー。
  ページを開いている間は5秒ごとに再送し、ページを離れると停止する。
- 保存は物理マップだけ。保存後、再起動で反映される（保存前の確認はプレビューで行う）。
- マップだけのJSON書き出し／読み込みと「現在の配線に戻す」（＝物理番号と論理番号が一致する配置）。
- 警告: 256個超過、物理LEDが割り当てられていない項目、論理範囲の重なり、参考電流の500mA超過。
- 保存済みのマップは行の形に復元する（マップ以外のデータは保存しない）。行の形にできないマップは、そのまま保持して警告を出す。

### 既存不具合の修正（Web）

- Backup ページから LED 設定を復元すると、色の値（`#rrggbb` 文字列）がファームウェアで 0（黒）として保存されていた。
  `WebApi.setLedOptions` で色を数値に変換してから送信するように修正した。

### 確認済みの内容（実機ではなく、開発用のモックサーバとブラウザで確認）

- 提供された設定と同じ構成で、初期表示が論理 0〜69 と完全に一致すること（Node での単体テストも実施）。
- 例: R3 に物理LED 6個、L3 の前に消灯 9個・物理LED 5個、全体 120個 → 生成されるマップが期待どおりで、保存して再読み込みしても同じ行に戻ること。
- 分割・結合、各テストモードで送信される指示の内容、LED設定ページから保存したときに物理マップが保持されること。
- スマホ幅（375px）で横スクロールが出ないこと、ダークモードでの表示。
- ビルド: 成功（text 1,289,668 B / bss 128,124 B）。実機での動作は未確認。

### 開発用モック

- `www/server/app.js` の `getLedOptions` を鬼紅闘匣の構成に変更し、`/api/ledTest` と `/api/setLedPhysicalMap` を追加した。
- `.claude/launch.json` に、モックAPI（8080番ポート）と UI（3000番ポート）を別々に起動する設定を追加した（ローカル用）。

## 4. ご相談・ご提供いただきたいこと

1. **現在の設定データ**: 上記 2.（`/api/getConfig` のJSON）が最も情報量が多いので推奨。Backupページのエクスポートもあれば併せて。
2. **ボード／MCU**: RP2040 か RP2350 か、使用中のボード定義（`configs/` のどれをベースにビルドしているか）とLEDデータピン。
3. **新テープの構成**: ケースLEDも同じ1本のテープに含めるか、別系統か。テープの始点（どのボタンから始まるか）。
4. **ボタン内のLED表現**: 1ボタン内の複数物理LEDは全て同色でよいか（論理1個→物理複数）、それとも内部で色を分けたいか。
5. **物理LED数の上限**: 将来含め 256 で足りるか。
6. **電源**: USBバスパワーのみか。現在の `brightnessMaximum` / 輝度段数。
7. 1.6 の既存不具合（Grid Gradient 速度クランプ等）を今回あわせて修正してよいか。
