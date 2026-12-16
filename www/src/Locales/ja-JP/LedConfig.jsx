export default {
	rgb: {
		'header-text': 'RGB LED 設定',
		'data-pin-label': 'データ端子 (-1 で無効)',
		'led-format-label': 'LED フォーマット',
		'led-layout-label': 'LED レイアウト',
		'leds-per-button-label': 'ボタン毎のLEDの数',
		'led-brightness-maximum-label': '最大輝度',
		'led-brightness-steps-label': '輝度ステップ',
	},
	player: {
		'header-text': 'プレイヤLED (XInput)',
		'pwm-sub-header-text':
			'PWM LEDの場合は各LED毎に専用のGPIO端子を割り当ててください',
		'rgb-sub-header-text':
			'RGB LED の場合、<1>RGB LEDボタン順序</1>で設定した最後のLEDボタンの次の値にしてください。<3>おそらく {{rgbLedStartIndex}}から開始。</3>',
		'pled-type-label': 'プレイヤLED種別',
		'pled-type-off': 'オフ',
		'pled-type-pwm': 'PWM',
		'pled-type-rgb': 'RGB',
		'pled-color-label': 'RGB PLED カラー',
	},
	case: {
		'header-text': 'ケース RGB LED',
		'sub-header-text':
			'ケースRGB LEDでは開始インデックスとLED数を設定してください。開始インデックスはボタンLEDの以降のインデックスであればプレイヤLEDおよびターボLEDの前後どちらも指定可能です。',
		'case-index-label': 'LED開始インデックス',
		'case-count-label': 'LED数',
		'case-type-label': '色種別',
		'case-type-off': 'オフ',
		'case-type-ambient': 'アンビエント',
		'case-type-linked': '同期',
		'brightness-label': 'ケースの輝度',
		'brightness-help-text':
			'ケースの輝度は、ボタンやレバーの明るさを1としたときのケースLEDの明るさです。ボタンとレバーの明るさは変わりません。',
		'count-mapped-text':
			'LED物理マッピングにより、ケースは実際には{{physical}}個のLEDで点灯します。ここの「LED数」は演出の計算に使う論理LEDの数なので、実際の個数に合わせる必要はありません。',
		'count-over-limit':
			'論理LEDは全体で100個までです。この開始インデックスで使えるLED数は最大{{max}}個で、超えた分は無視されます。',
		'count-too-few':
			'マッピングやレバー方向の設定で{{needed}}個まで使っています。LED数がこれより少ないと、一部のケースLEDが点灯しません。',
		'count-fix-button': 'LED数を{{needed}}にする',
	},
	'pled-pin-label': 'PLED #{{pin}} GPIO 端子',
	'pled-index-label': 'PLED #{{index}} インデックス',
        'rgb-order': {
                'header-text': 'RGB LED ボタン順序',
                'sub-header-text':
                        'ここではどのボタンにRGB LEDが実装されているか及び制御基板からどの順序で配線されているかを設定できます。この設定は一部のLEDアニメーションや静的テーマの機能で利用されます。',
                'sub-header1-text':
                        'アイテムをドラッグ＆ドロップで順序変更してRGB LEDの有効化と順序を設定してください。',
                'available-header-text': '利用可能ボタン',
                'assigned-header-text': '割当済みボタン',
        },
        'turn-off-when-suspended': 'サスペンド中はオフにする',
        grid: {
                'header-text': 'グリッドグラデーションプリセット',
                'sub-header-text':
                        '内蔵のグリッドグラデーションアニメーションプリセットを設定します。これらの色とインデックスはコントローラーに保存され、通常のLEDアニメーションのホットキーで切り替えできます。',
                'gradient-a': 'グラデーションカラーA',
                'gradient-b': 'グラデーションカラーB',
                'gradient-c': 'グラデーションカラーC',
                'gradient-d': 'グラデーションカラーD',
                'button-press': 'ボタン押下カラー',
                'lever-normal': 'レバー通常カラー',
                'lever-press': 'レバー押下カラー',
                'case-normal': 'ケース通常カラー',
                'case-press': 'ケースレバー押下カラー',
                'speed-label': 'グラデーション速度',
                'preset-label': 'グリッドレイアウトプリセット',
                'preset-a': 'プリセットA: レバー別色＋11ボタンレイアウト',
                'preset-b': 'プリセットB: レバーとボタンの7×4グリッド',
                'speed-very-slow': 'とても遅い',
                'speed-slow': '遅い',
                'speed-normal': '普通',
                'speed-fast': '速い',
                'speed-very-fast': 'とても速い',
                'case-gradient-label': '上下左右以外のケースLED',
                'case-gradient-off': 'ケース通常カラーで固定',
                'case-gradient-forward': 'ボタンと同じグラデーション',
                'case-gradient-reverse': 'ボタンと同じグラデーション（逆向きに流す）',
                'case-gradient-help':
                        '「上下左右以外のケースLED」は、下の上下左右の欄に番号がないケースLEDのことです。グラデーションにすると、カラーA〜Dと速度をボタンと共有します。',
                'case-help-text':
                        'ケースLEDの番号は、ケースRGB開始位置からの相対値ではなく、論理LEDの番号そのものです。空欄の場合はその方向のLEDをスキップします。',
                'case-up-label': '上方向のケースLED',
                'case-down-label': '下方向のケースLED',
                'case-right-label': '右方向のケースLED',
                'case-left-label': '左方向のケースLED',
        },
};
