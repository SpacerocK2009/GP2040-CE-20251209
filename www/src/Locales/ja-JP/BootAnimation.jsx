export default {
	'header-text': '起動アニメーション',
	'intro-text':
		'起動時にOLEDへ表示するGIFアニメーションを、入力モードごとに書き込みます。GIFはこの画面で128×64の白黒に変換され、プレビューで見え方を確認してから書き込めます。書き込んだアニメは、ファームウェアに組み込まれているアニメより優先されます。',
	'splash-note':
		'表示するには「ディスプレイ設定」でスプラッシュモードを有効にしてください。反映は次回の起動からです。',
	'duration-note':
		'アニメは最後まで再生され、最後のフレームで止まります。ディスプレイ設定の「スプラッシュ表示時間」がアニメより短くても最後まで再生します。アニメが終わったらすぐ切り替えたいときは 1 秒に、0 にするとループ再生します。',
	unavailable:
		'このファームウェアではアニメ用の保存領域が使えないため、書き込みできません（ファームウェアが大きすぎます）。',
	'load-error': 'コントローラーから情報を取得できませんでした。',
	'slot-xinput': 'XInput',
	'slot-ps5': 'PS5（P5General・PS5 共通）',
	'slot-switchpro': 'Switch Pro',
	'slot-default': 'その他のモード',
	'status-stored':
		'書き込み済み: {{name}}（{{frames}}フレーム、{{seconds}}秒、{{kb}}KB）',
	'status-builtin':
		'ファームウェア内蔵のアニメ（{{frames}}フレーム、{{seconds}}秒）',
	'status-none': 'アニメなし（従来の静止画を表示）',
	'file-label': 'GIFファイルを選ぶ',
	'file-help':
		'推奨: 128×64ピクセル、黒背景に白、1〜3秒、フレーム間隔33ms以上。違うサイズは縦横比を保って縮小します。',
	'threshold-label': '白黒のしきい値: {{value}}',
	'threshold-help': '明るさがこの値以上の部分が光ります。',
	'invert-label': '白黒を反転（白地に黒で描いた絵）',
	'dither-label': 'ディザリング（濃淡を点の密度で表現）',
	'preview-label': 'OLEDでの見え方',
	summary: '{{frames}}フレーム、{{seconds}}秒、{{kb}}KB（上限 {{maxKb}}KB）',
	'too-large':
		'データが上限を超えています。フレーム数を減らすか、変化の少ない絵にしてください。',
	'too-many-frames': 'フレームが{{max}}枚を超えています。',
	'decode-error': 'GIFとして読み込めませんでした: {{error}}',
	'upload-button': '書き込む',
	uploading: '書き込み中… {{percent}}%',
	'cancel-button': '選択を取り消す',
	'clear-button': '書き込んだアニメを削除',
	'clear-confirm':
		'{{slot}} に書き込んだアニメを削除しますか？内蔵アニメ（無ければ静止画）に戻ります。',
	'upload-success': '書き込みました。次回の起動から表示されます。',
	'upload-failed':
		'書き込みに失敗しました（{{step}}: {{error}}）。もう一度お試しください。続けて失敗する場合は、コントローラーを再起動してからお試しください。',
	'error-network': '通信エラー',
	'error-param': '送信データが不正',
	'error-unavailable': '保存領域が使えない',
	'error-memory': 'メモリ不足',
	'error-flash': 'フラッシュへの書き込み失敗',
	'error-verify': '書き込んだデータの確認に失敗',
	'clear-success': '削除しました。',
	'clear-failed': '削除に失敗しました。',
};
