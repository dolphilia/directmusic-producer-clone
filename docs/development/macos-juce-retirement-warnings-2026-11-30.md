# 単一ボタンの生成警告を専用NSViewに提示

2026-11-30。比較基準は展開候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。試作の展開arm64実行ファイルは `4c3dd13e30d4caf0cfb87d92155d4343d7d91f384efbb663f5caed0c2ef6f265`、アドホック署名ZIPは `f1dcd8d9e578c01caa4c0c0d914b6e4264af92a8ba93f41ae9286b8f49d73510`。空の場所に展開して `codesign --verify --deep --strict` を実行した。英語1280 pt・Retina 2×、`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS` を両方で1、試作に `PRODUCER_NATIVE_WARNING=1` を使用した。`S3 Study.pro`（`a7fc6e9acbd3e6b7436051fe76b83928824a9f9e78aae90a7732feb524ec50af`）、UI設定（`54d7cb134c4028fb191aab0e0ba71aef51276f83f7d1ca93615cfa1e7c8971aa`）を試行ごとに複製した。[警告の先行比較](macos-reskia-bookmark-transport-integration-2026-11-29.md#dls試聴先)

単一ボタンの生成警告で、本文側の背景・ベベル、見出し、折返し、既存 `warning.svg` を固定Reskiaで描いた。アイコンはC APIのSVG DOMから同じサーフェスへ提示する。既存ホストが警告のサイズ、配置、本文のAX、ボタン帯とOKの入力を持つ。両試行で先行候補の `Classic message box` と試作の `Warning body: dedicated Reskia NSView`、`Classic message box button strip` を比較した。本文・アイコンの表示領域に先行の描画を呼ぶ経路は試作設定で外した。[本文を接続する箇所](../../apps/desktop/src/appearance/ProducerLook.cpp) · [SVGと組版](../../apps/desktop/src/sequence/SequenceRaster.cpp)

- **親付きの警告**。DLS ConditionsのAdd DLS audition targetを押し、名前を `Invalid rate`、再生レートを1 HzにしてOK。`Associated message box` と2行本文の警告が開いた。両方で警告窓は `(12, 65)` の462×166 pt、ボタンは `(213, 183)` の60×40 pt、本文のAXは `(22, 75)` の442×156 pt。画像306,768画素中8,791画素が異なり、最大成分差199。折返しとボタン領域は一致した。OKで閉じるとMac Software Synthesizerを保持し、DeleteとEditが無効。閉じた後のAXに単独のフォーカス項目がない点も一致した。
- **既定生成の警告**。Command＋Shift＋NでNew Projectを開き、名前を空白にしてCreateを押した。`Default message box` と `Name must not be empty` が表示された。両方で本文は `(495, 343)` の330×140 pt、ボタンは `(655, 475)` の60×40 pt。画像320,000画素中3,945画素が異なり、最大成分差206。OKで元のProjectへ戻り、Projectと参照ファイルの入力ハッシュを維持した。

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `native-warning-and-popup/` と `generated-warning-baseline/` の `*-checked-dls-direct/edit/`、`*-empty-project-dls-direct/edit/`。`input.sha256`、`final.sha256`、画像、窓一覧、AX、通常ログを保管した。Reskia有効Releaseの全160 CTestが成功した。ファイル保存確認やFileOutput専用警告、入力欄を併せ持つ警告の本文とボタン帯は後続。[警告の台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)
## 単一ボタンの提示の追試

生成警告の本文に続き、下端の背景とOKボタンの枠、文字、通常・ホバー・押下・フォーカスを同じ専用NSViewに載せた。アプリの既存ボタンが座標、キーボード操作と結果を保持し、描画側へ状態を渡す。`ClassicButtonPaint` を独立ラスタターゲットに置き、2×の通常・ホバー・押下・無効とフォーカス点をCTestで照合した。[直接描画](../../apps/desktop/src/appearance/ClassicButtonPaint.cpp) · [生成警告の接続](../../apps/desktop/src/appearance/ProducerLook.cpp)

候補 `4beb75bfeb13ad2ce5e310ee50f07ca157245161d4cd1b57845edb518f5b6341`、ZIP `0e64754dd055bd793c12d6ad7114df6a01b472c2b8c4d6eb641b0bc14a376adb`。空の場所へ展開した署名済みarm64と先行候補を、英語1280 pt・2×、AppKit窓・Reskia共通部品の同じ設定で比較した。試作だけ `PRODUCER_NATIVE_WARNING=1`。Core Audioが応答を返さなかったため、この追試は同じプロセス内で音声デバイスなしを返す診断ライブラリを使った。診断ファイルは `external-audio-diagnostic/no-hardware.dylib`（`c44a72deccb6fa96cff2cbb46620397f5ad3ebe9e2e5cfa4d442b457a794f8d7`）。配布ZIPの外に置いた。音声機器の初期化以外は既存の通常入口から操作した。[通常起動で止まった箇所](macos-juce-retirement-guid-file-details-2026-11-30.md#dls-waveと再試験)

- `S3 Study.pro` のDLS Audition Targetに1 Hzを設定した。警告窓は両方462×166 pt、OKは `(213, 183, 60, 40)` pt。ホバー、押下中、マウス解放で閉じた直後を採取した。OKの9,600画素のRGB差は通常170、ホバー170、押下169画素で、文字輪郭周辺に分布した。試作のホバーは7,647画素、押下は8,467画素が状態の切替で変化した。閉じた後はDLS試聴先の削除が無効な初期状態。素材のハッシュは一致した。
- New Projectの名前欄に空白を入力し、Createで `Name must not be empty` を表示した。400×200 ptの警告窓とOKの位置は同じ。Returnで閉じ、元のProjectとハッシュを保持した。同範囲のRGB差は170画素。両試行で専用NSViewへの経路を記録し、対象警告の従来ボタン面・文字の描画ログは0件だった。

比較素材のProject SHA-256は `a7fc6e9acbd3e6b7436051fe76b83928824a9f9e78aae90a7732feb524ec50af`、設定は `54d7cb134c4028fb191aab0e0ba71aef51276f83f7d1ca93615cfa1e7c8971aa`。証拠は同じ外部作業ルートの `generated-warning-baseline/button-*-dls-direct/` と `button-pixels.json`。Releaseの全160 CTestが成功した。後続の再試験は音声デバイスが利用できる通常候補での再実行、複数ボタン、保存確認、FileOutput専用警告。
