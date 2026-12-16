upstream_ref: upstream/main
upstream_commit: 3381b38073185dfff9cd059e4a60d962d9ebd100
custom_commit: 4bf608ffd41a5dd808882750eab3b9f34324c99d

# カスタマイズ概要

## WebConfig
### P5General OLED制御UIの撤去
- 目的: #1659/#1660/#1661 の取り込みによりP5General利用時のOLED書き込みに起因する認証遅延が解消されたため、専用のOLED抑制設定を撤去する。
- 変更点: DisplayConfigページ、WebConfig API、保存設定、DisplayAddonからP5General専用OLEDオプションを削除し、共通のDISPLAY_FRAME_INTERVAL_MSに統一。
- 影響範囲: WebConfig UIとdisplayOptions値。既存保存値 disableWhenP5General / p5GeneralOledSafeMode / p5GeneralOledMode は現行ファームウェアでは無視される。

### Grid Gradientプリセット設定UIの追加
- 目的: コントローラ内蔵のGrid GradientアニメーションをWebConfigから配色・速度・プリセットを設定できるようにするため。
- 変更点: LEDConfigページにGrid Gradientセクションを新設し、4色グラデーション、押下色、レバー/ケース色、速度、プリセット、ケースLED番号入力を追加。色選択は共通ピッカーで操作。送信時に数値・配列を整形してAPIへ渡す。表示用の速度ラベルを各ロケールに追加。【F:docs/_customization_evidence/full.patch†L2377-L2764】【F:docs/_customization_evidence/changed_files_name_status.txt†L34-L48】
- 影響範囲: WebConfig LED設定UIと保存されるanimationOptions/ledOptions。
- 関連ファイル: www/src/Pages/LEDConfigPage.jsx、www/src/Services/WebApi.js、www/src/Services/Utilities.ts、www/src/Locales/*/LedConfig.jsx。【F:docs/_customization_evidence/changed_files_name_status.txt†L34-L53】
- 設定項目: gridGradientColorA/B/C/D, gridButtonPressColor, gridGradientSpeed, gridGradientPreset, gridLeverNormalColor, gridLeverPressColor, gridCaseNormalColor, gridCaseLeverPressColor, gridCaseUp/Down/Right/LeftIndices。
- 注意点: ケースLEDインデックスは4要素までを数値または空欄で入力し、負値は送信前に無視される。プリセットは0/1のみ。 
- 関連コミット: e6515608, 9c1b4f35, 84d6ccba, 8281e143, c32fa3d9, 3399e96b, c08bfe9e, 5f1f7a92, 80301f7c, d0efd397, a720899e, 8225eb8a, e1587bdd, 5ad356aa, acf094ca, 34bd00ce, 9948046d, 5ec3b452。【F:docs/_customization_evidence/commits.txt†L8-L29】

## OLED
### P5GeneralモードのOLED描画
- 目的: P5Generalでも通常のOLED更新経路を使用し、ボードごとの差分はDISPLAY_FRAME_INTERVAL_MSのビルド時上書きで扱う。
- 変更点: P5Generalモード検出によるOLED無効化・専用ペーシングを削除し、DisplayAddonの描画間隔を共通のDISPLAY_FRAME_INTERVAL_MSに統一。
- 影響範囲: 全入力モードのOLEDレンダリング周期。P5General専用の保存設定はなし。

## ディスプレイ
### 入力モード別の起動アニメーション
- 目的: 起動時のOLEDスプラッシュを、入力モードに合わせたGIFアニメーションにするため。
- 変更点: XInput / P5General・PS5（共通） / Switch Pro / その他（任意）の4枠のGIFを、ビルド前に1ビット・XOR差分・PackBits形式へ変換してファームに埋め込み、SplashScreenで再生する。該当GIFが無いモードは従来の静止画。
- 影響範囲: スプラッシュ有効時の起動画面のみ。OLED周期・転送量は従来どおり。
- Web設定: 「起動アニメーション」ページでGIFを選び、ブラウザ内で変換・プレビューして書き込める。フラッシュの専用領域（0x101B8000〜、256KB）に保存し、組み込みアニメより優先される。
- 関連ファイル: assets/boot-animations/*.gif, tools/bootanim/gif2bootanim.py, src/display/ui/screens/BootAnimation*.cpp, headers/display/ui/screens/BootAnimation.h, src/display/ui/screens/SplashScreen.cpp。
- 注意点: 本家でPS5ネイティブモードが追加されたら、BootAnimation.cppの`bootAnimationIdForInputMode()`にそのcaseを足す。詳細は docs/boot-animation.md。

## LED
### Grid Gradientアニメーションの追加
- 目的: 4色波形を用いた新しいグリッド型LEDアニメーションを内蔵し、ボタン/レバー/ケースの状態に応じた配色と速度を制御するため。
- 変更点: AnimationEffectsにEFFECT_GRID_GRADIENTを追加し、GridGradientクラスで列ごとの波形生成、プリセットB配置、押下/レバー/ケース色の反映、速度列挙を実装。Case RGBがGrid Gradient中は既存アンビエント処理を無効化。プリセットBは7x4配置をハードコードし、速度・間隔のテーブルを定義。【F:docs/_customization_evidence/full.patch†L440-L454】【F:docs/_customization_evidence/full.patch†L760-L980】【F:docs/_customization_evidence/full.patch†L617-L624】
- 影響範囲: LEDアニメーション選択時の挙動、Case RGBとの連携、設定保存フォーマット。
- 関連ファイル: proto/enums.proto, proto/config.proto, src/animationstation/effects/gridgradient.cpp, headers/animationstation/effects/gridgradient.h, src/animationstation/animationstation.cpp, src/addons/neopicoleds.cpp。【F:docs/_customization_evidence/changed_files_name_status.txt†L6-L20】【F:docs/_customization_evidence/changed_files_name_status.txt†L15-L18】
- 設定項目: GridGradientSpeed列挙（very slow/slow/normal/fast/very fast）、グラデーション4色、押下色、レバー/ケース色、ケースLED番号、プリセット選択。
- 注意点: ケースLEDの番号は論理LEDの絶対番号（caseRGBIndexからの相対値ではない）で、caseRGBIndex〜caseRGBIndex+caseRGBCount-1の範囲外は実行時に無視。プリセットBは固定マスク配置。 
- 関連コミット: e6515608以降のGrid Gradient系列。【F:docs/_customization_evidence/commits.txt†L8-L29】

## 入力
### Stick & 11Buttonsレイアウトの追加
- 目的: スティック＋11ボタン構成の表示/マッピングをサポートするため。
- 変更点: 左右レイアウト列挙にBUTTON_LAYOUT_STICK_11BUTTONS/Bを追加し、WebConfigのレイアウト選択肢に表示名を追加。【F:docs/_customization_evidence/full.patch†L2180-L2193】【F:docs/_customization_evidence/full.patch†L48-L52】
- 影響範囲: レイアウト選択UIと対応するレイアウト解釈。
- 関連ファイル: proto/enums.proto, www/src/Locales/en/LayoutConfig.jsxなどロケール群。【F:docs/_customization_evidence/changed_files_name_status.txt†L15-L48】
- 設定項目: buttonLayout/buttonLayoutRightで新レイアウトを選択可能。
- 注意点: 実機配線との対応は要確認。関連コミット群でレイアウト微調整あり（de90e1fd, 1c602f7b, 96052698, 65d3d196）。【F:docs/_customization_evidence/commits.txt†L19-L22】

## ビルド
### GridGradientソースのビルド登録
- 目的: 新規アニメーション効果のソースをビルド対象に含めるため。
- 変更点: CMakeListsにsrc/animationstation/effects/gridgradient.cppを追加。【F:docs/_customization_evidence/full.patch†L1-L10】
- 影響範囲: ファームウェアビルド構成。
- 関連ファイル: CMakeLists.txt。【F:docs/_customization_evidence/changed_files_name_status.txt†L1-L1】
- 設定項目: なし。
- 注意点: 追加ファイル未反映でビルド失敗する可能性があったための登録。関連コミットはGrid Gradient追加系列を参照。【F:docs/_customization_evidence/commits.txt†L8-L29】

## その他
### P5General OLEDテクニカルノートの更新
- 目的: P5General専用OLED制御の撤去後の現行動作を文書化するため。
- 変更点: docs/P5General_OLED_notes.mdを、共通DISPLAY_FRAME_INTERVAL_MSを使用する説明と削除済み設定項目の一覧に更新。
- 影響範囲: ドキュメントのみ。
- 関連ファイル: docs/P5General_OLED_notes.md。
- 設定項目: なし。

# 付録: 変更ファイル一覧
```
A       docs/P5General_OLED_notes.md
M       CMakeLists.txt
M       headers/addons/display.h
M       headers/addons/neopicoleds.h
M       headers/animationstation/animationstation.h
A       headers/animationstation/effects/gridgradient.h
A       headers/animationstation/effects/noanimation.h
M       headers/buttonlayouts.h
M       headers/display/GPGFX.h
M       headers/display/ui/elements/GPScreen.h
M       headers/drivers/p5general/P5GeneralDriver.h
M       headers/interfaces/i2c/displaybase.h
M       headers/interfaces/i2c/ssd1306/tiny_ssd1306.h
M       headers/layoutmanager.h
M       proto/config.proto
M       proto/enums.proto
M       src/addons/display.cpp
M       src/addons/neopicoleds.cpp
M       src/animationstation/animationstation.cpp
A       src/animationstation/effects/gridgradient.cpp
M       src/config_utils.cpp
M       src/display/GPGFX.cpp
M       src/display/ui/elements/GPScreen.cpp
M       src/drivers/p5general/P5GeneralDriver.cpp
M       src/gp2040aux.cpp
M       src/interfaces/i2c/ssd1306/tiny_ssd1306.cpp
M       src/layoutmanager.cpp
M       src/webconfig.cpp
M       www/src/Icons/Flags/koKR.tsx
M       www/src/Icons/Flags/trTR.tsx
M       www/src/Locales/de-DE/DisplayConfig.jsx
M       www/src/Locales/en/DisplayConfig.jsx
M       www/src/Locales/en/LayoutConfig.jsx
M       www/src/Locales/en/LedConfig.jsx
M       www/src/Locales/es-MX/DisplayConfig.jsx
M       www/src/Locales/es-MX/LayoutConfig.jsx
M       www/src/Locales/fr-FR/DisplayConfig.jsx
M       www/src/Locales/fr-FR/LayoutConfig.jsx
M       www/src/Locales/ja-JP/DisplayConfig.jsx
M       www/src/Locales/ja-JP/LayoutConfig.jsx
M       www/src/Locales/ja-JP/LedConfig.jsx
M       www/src/Locales/ko-KR/DisplayConfig.jsx
M       www/src/Locales/ko-KR/LayoutConfig.jsx
M       www/src/Locales/pt-BR/DisplayConfig.jsx
M       www/src/Locales/tr-TR/DisplayConfig.jsx
M       www/src/Locales/tr-TR/LayoutConfig.jsx
M       www/src/Locales/zh-CN/DisplayConfig.jsx
M       www/src/Locales/zh-CN/LayoutConfig.jsx
M       www/src/Pages/DisplayConfig.jsx
M       www/src/Pages/LEDConfigPage.jsx
M       www/src/Pages/PinMapping.tsx
M       www/src/Services/Utilities.ts
M       www/src/Services/WebApi.js
```
