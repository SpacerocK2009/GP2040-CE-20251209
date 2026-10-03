# P5General Core0・通常OLEDの実機確認済み構成

2026-10-03、HautePadXのPS5実機でP5General認識、機敏なOLED表示、機敏な入力反映を確認した構成。

## 採用した変更

- USB Hostが既に実行されているCore0へ、既存のP5Generalドングルprocess呼び出しをCore1から移動。
- P5Generalでも`DISPLAY_FRAME_INTERVAL_MS=33`（約30.3Hz）を使用。OLEDの転送処理、独自レイアウト、Grid Gradientは従来のまま。
- 認証、deferred report、スティック保持、独自アナログ処理は正常だった開始版の処理を維持。
- nanopb生成用のビルド依存に`setuptools<81`を指定。

TinyUSBは`9865cba11ecbcdd25237ba9cf4ccbe3fd1fd821d`、Pico PIO USBは`37965f8895fffb4ffacace86e1f731f908dc18e0`を維持する。#1698を含む新USB構成は実機で認識不能などの回帰が出たため、今回のmainには採用しない。詳細な発生機序は未確定。

## OLED周期の比較

`P5GENERAL_OLED_SAFE_MODE`のデフォルトはOFF。

| CMake指定 | P5GeneralのOLED周期 |
| --- | --- |
| `-DP5GENERAL_OLED_SAFE_MODE=OFF` | 33ms、約30.3Hz（通常版） |
| `-DP5GENERAL_OLED_SAFE_MODE=ON` | 250ms、4Hz（比較用safe版） |

通常モードとWeb設定モードはどちらも33ms。既存のCMakeキャッシュはデフォルト変更に追従しないため、再設定ではON/OFFを明示する。デバッグ用`P5GENERAL_DISABLE_OLED`も維持する。

## ビルドと検証

ボード設定は`Haute42COSMOX`、PICO_BOARDは`pico`、SDKは2.1.1、Releaseビルドを使用した。実ソースの描画周期判定を抽出したテストで、通常33ms／safe250msと周期の境界を確認。入力・認証・USB・保存・LED・OLED転送ソースが正常なCore0比較版と同一であることを確認した。

実機確認したUF2の埋め込み版は`v0.7.12-125-g566e9ed`。

SHA256：`ED74F145EF702C9DEFE54D6B60248572CC8C496FACF8D681B0F87D7A4B6F51B8`。

mainの文書追加後に再ビルドすると版表示は変わるが、この文書追加はファームウェア実装を変えない。UF2はGitには追加せず、ローカルの`build/haute42-p5-stable-normal`に実機確認済みの同一ファイルを保存した。

長時間接続、再接続・再認証、連打・同時押し、スティック往復と自動校正、LEDとOLEDの同時使用は引き続き確認する。今回の確認は無遅延や全条件での正常動作を保証するものではない。
