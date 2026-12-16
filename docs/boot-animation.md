# 起動アニメーション（モード別GIF）

起動時のOLEDスプラッシュを、入力モードに応じたGIFアニメーションにする機能。

## 動作

| 起動時の入力モード | 表示されるアニメ |
| --- | --- |
| XInput | `assets/boot-animations/xinput.gif` |
| P5General | `assets/boot-animations/ps5.gif` |
| PS5（`INPUT_MODE_PS5`） | `assets/boot-animations/ps5.gif`（P5Generalと共通） |
| Switch Pro | `assets/boot-animations/switchpro.gif` |
| その他のモード | `assets/boot-animations/default.gif`（任意）。無ければ従来の静止画 |

各モードのアニメは次の優先順で選ばれる。

1. Web設定の「構成設定 → 起動アニメーション」で書き込んだアニメ
2. ファームウェアに組み込んだアニメ（`assets/boot-animations/*.gif` から生成）
3. 従来の静止画

- Web設定の「ディスプレイ設定 → スプラッシュモード」が有効（静止画）のときだけ表示される。無効なら従来どおり何も出ない。
- アニメは1回再生して最後のフレームで止まる。表示時間は「スプラッシュ表示時間」の設定値だが、アニメより短い値でも最後まで再生する。
  - Web設定では秒で入力する（Web設定が保存時にミリ秒へ変換する。ボード設定ファイルの `SPLASH_DURATION` はミリ秒）。
  - アニメが終わったらすぐボタン画面にしたいときは 1（秒）にする。アニメが1秒より長ければ、アニメの終わりで切り替わる。最後のフレームを少し見せたいなら、アニメの長さより長い秒数を入れる。
- スプラッシュ表示時間が 0（常時表示）のときと、Web設定モードのスプラッシュ確認画面ではループ再生する。
- 描画は既存のOLED周期（33ms、約30fps）のまま。OLEDへの転送量は静止画のときと同じで、P5Generalの通信タイミングは変わらない。
  `P5GENERAL_OLED_SAFE_MODE=ON`（250ms周期）でビルドした場合は、途中のフレームを飛ばして時間どおりに進む。

### PS5ネイティブ対応への備え

モードとアニメの対応は `src/display/ui/screens/BootAnimation.cpp` の `bootAnimationIdForInputMode()` の1か所だけにある。
本家で PS5 ネイティブモードが新しい `InputMode` として追加されたら、取り込み時にその `case` を P5General の隣に1行足せば、同じ `ps5.gif` が表示される。
既存の `INPUT_MODE_PS5` はすでに `ps5.gif` に対応済み。

## Web設定から書き込む

「構成設定 → 起動アニメーション」（`/boot-animation`）で、モードごとにGIFを選んで書き込める。ファームウェアの再ビルドは不要。

- GIFはブラウザ内で128×64の白黒に変換される（ファームウェア組み込み時と同じ変換。128×64のGIFならPythonツールと同じデータになる）。
- プレビューで見え方を確認しながら、白黒のしきい値・反転・ディザリングを調整できる。
- 1モードあたり60KB・255フレームまで。超えると書き込みボタンが押せない。
- 「書き込んだアニメを削除」で、組み込みアニメ（無ければ静止画）に戻る。
- 反映は次回の起動から。

### 保存場所

Web設定から書き込んだアニメは、設定保存領域（フラッシュ末尾32KB、`0x101F8000`〜）の直前に設けた256KBの専用領域（`0x101B8000`〜）に、モードごと64KBずつ保存する。
設定のバックアップ・リセットとは独立している（設定をリセットしてもアニメは消えない）。

- 書き込みは4KBずつ、もう片方のコアを一時停止して行う。最後にCRCと全フレームを確認してからヘッダを書くので、途中で失敗・切断してもそのモードは空のまま（組み込みアニメが使われる）。
- 起動時にもCRCとフレーム構造を確認し、壊れていれば組み込みアニメに戻る。
- ファームウェアがこの領域まで大きくなった場合は書き込みを拒否する（現在のファームウェアは約1.3MBで、約480KBの余裕がある）。
- 別のファームウェア（本家など）を書き込むとこの領域は使われないが、消えもしない。

## GIFの仕様（Codexに渡す内容）

| 項目 | 指定 |
| --- | --- |
| サイズ | **128×64ピクセル**（違うサイズは縦横比を保って縮小し、余白を黒で埋める） |
| 色 | **黒背景に白で描く**。OLEDは白い部分が光る。白黒2値が最も確実（中間色はしきい値128で白か黒になる） |
| フレーム数 | 1アニメ255枚まで。目安は20〜60枚 |
| フレーム間隔 | 33ms以上を推奨（OLEDは約30fpsが上限）。GIF内のフレームごとの間隔をそのまま使う |
| 長さ | 1〜3秒程度を推奨。起動完了がその分遅く見えるわけではない（入力は裏で動いている） |
| ループ設定 | どちらでもよい（ファーム側で決める） |
| 透明 | 透明部分は黒として扱う |
| ファイル名 | `xinput.gif` / `ps5.gif` / `switchpro.gif`（任意で `default.gif`） |

1ピクセル幅の細い線や小さい文字は、実機のOLEDでは見えにくいことがある。2ピクセル以上の太さを推奨。
フラッシュ容量は合計192KBを目安に。画面の大部分が毎フレーム変わる絵（全面ノイズなど）は容量が大きくなる。

### Codexへの依頼文の例

> GP2040-CE（アーケードコントローラ）の起動時にOLEDへ表示するGIFアニメを3本作ってください。
> 仕様: 128×64ピクセル、黒背景に白一色（白黒2値、グレーやアンチエイリアス無し）、1〜3秒、フレーム間隔は40ms程度、線の太さは2px以上。
> 1. xinput.gif: XInput（PC/Xbox系）モードで起動したとき用
> 2. ps5.gif: PS5用（P5General/PS5ネイティブ共通）
> 3. switchpro.gif: Nintendo Switch Proコントローラーモード用
> 最後のフレームで止まって表示され続けるので、最後のフレームが完成形になるようにしてください。
> 出力先: assets/boot-animations/
> 作成後に `python tools/bootanim/gif2bootanim.py --preview build-bootanim-preview` を実行し、プレビューGIFで見え方を確認してください。

既存のゲーム機やメーカーのロゴをそのまま使う場合は、個人利用の範囲にとどめること。

## ファームウェアに組み込む手順

Web設定から書き込むなら不要。新しくファームウェアを書き込んだ直後から、そのアニメを出したいときに使う。

1. GIFを `assets/boot-animations/` に置く（同名で上書き）。
2. 変換する（Pillowが必要: `pip install pillow`）。

   ```
   python tools/bootanim/gif2bootanim.py --preview build-bootanim-preview
   ```

   `src/display/ui/screens/BootAnimationData.cpp` が再生成される。`build-bootanim-preview/*_oled_preview.gif` は
   OLEDでの見え方（白黒化後、4倍拡大）。
   - 黒い線で白地に描いた絵なら `--invert`、写真のような濃淡のある絵なら `--dither`、白黒の境目は `--threshold 100` などで調整。
3. 通常どおりファームウェアをビルドする。変換済みの `.cpp` をコミットするので、ビルド自体にPillowは不要。

アニメを無くしたいモードは、そのGIFを削除して変換し直すと従来の静止画に戻る。

## ファイル

- `assets/boot-animations/*.gif` — 元のGIF（現在は `tools/bootanim/make_placeholders.py` で作った仮アニメ）
- `tools/bootanim/gif2bootanim.py` — GIF → ファームウェア用データの変換
- `src/display/ui/screens/BootAnimationData.cpp` — 生成物（手で編集しない）
- `src/display/ui/screens/BootAnimation.cpp`, `headers/display/ui/screens/BootAnimation.h` — モード対応とフレーム展開
- `src/display/ui/screens/BootAnimationStore.cpp`, `headers/display/ui/screens/BootAnimationStore.h` — Web設定から書き込んだアニメのフラッシュ保存
- `src/webconfig.cpp` — `/api/getBootAnimations`, `/api/setBootAnimationBegin|Chunk|Commit|Clear`
- `www/src/Pages/BootAnimationPage.jsx`, `www/src/Services/BootAnimation.js` — Web設定の画面、GIFの読み込みと変換
- `src/display/ui/screens/SplashScreen.cpp` — 再生

データ形式: 各フレームは128×64の1ビット画像（1024バイト、行順、MSBが左端）を前フレームとXORし、PackBitsで圧縮したもの。
