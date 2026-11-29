# 標準アラート、専用Propertiesとバッキング倍率の比較

段階6で、既定と親コンポーネント経由の両方の `createAlertWindowForOptions` にReskiaのAppKitバッキングを接続した。JUCEの既存ファクトリがボタンの順序、戻り値とショートカットを設定した後、描画経路を選ぶ。アプリが直接作る標準アラートは共通クラスから表示時に切り替える。ボタンの独自描画を既に使う共通アラートはその外観を引き継いだ。今回比較したAboutなどには従来のV4の暗色系外観が残るため、クラシック外観の統一は台帳で追う。[既定の生成アラート](../../apps/desktop/src/appearance/ProducerLook.cpp#L59) · [親付きの生成アラート](../../apps/desktop/src/appearance/ProducerLook.cpp#L1257) · [アプリで組むアラート](../../apps/desktop/src/appearance/ProducerLook.cpp#L341)

通常構成・Reskia構成のarm64 Releaseを構築し、CTestは各159件成功。署名を確認してZIPから展開した実行ファイルのSHA-256は `59bb318ac1be7c29491cafc1c40b001ac4e9dba396ff4f052559c4317f693bc0`。候補、ソース・入力のハッシュ、操作スクリプト、画像、ログは外部ディスクの `scratch/reskia-appkit-alerts.s9yD3C/` にある。同じarm64候補、AppKit窓、Reskiaの共通部品と編集画面を使い、`PRODUCER_APPKIT_RESKIA_FRAME` で従来の提示とReskiaのバッキング描画を比べた。一時的な画面切替を除く試験は英語・1280 pt・Retina 2倍で行い、操作用Projectは `local/` へ別々に複製した。

## 標準アラートとプラグイン割当

- `Count Study.pro` からAboutを開き、ReturnとEscの両方で閉じた。新規Projectの名前に `Project Scratch` を入力し、Escで元のSix Eightに戻った。両方式のボタンと入力欄のAX、窓の位置と寸法、入力Projectのバイトが一致した。Aboutの比較領域は344,312画素中333,887画素が一致し、文字やアイコンの輪郭を含む描画差がある。ログで既定ファクトリと直接生成アラートのバッキング選択を確認した。証拠は `standard-*/en-reskia/` と `about-pixels.txt`。
- `StylePlayer Proof.pro` でモーダル窓のStylePlayer MenuからAboutを開いた。戻り値付きのアラートをEscで閉じ、親ダイアログに戻ることと同じコントロールが選べることを確認した。Reskia側のログで親付きファクトリのバッキング選択を確認した。証拠は `instrument-*/style-reskia/`。
- `Start Length Proof.pro` から新規の空DLS Collectionを一時作成した。空のInstrumentsへの挿入で、Wave追加を促すDLS Designerの警告が出た。OKでTreeへ戻り、終了時に保存確認のNoを選ぶと入力Projectの全ファイルが元のSHA-256を保持した。Reskia側のログで新規ファイル、警告、保存確認のバッキング選択を確認した。証拠は `dls-*/segment-reskia/dls-warning/`。[DLS警告と保存確認の基準](macos-reskia-batch-warnings-2026-11-29.md)
- `Rack comparison.pro` で、アプリのPlug-in Instruments一覧に利用できないプラグインとDLSMusicDeviceが表示された。PChannel 2のDLSMusicDeviceの編集窓を開閉し、割当一覧へ戻った。Reskiaでのバッキング選択はホストの割当一覧に適用した。合成VST3の専用編集画面とJUCEの汎用エディターは引き続き台帳で扱う。証拠は `instrument-*/plugin-reskia/`。[プラグインの比較基準](macos-reskia-styleplayer-plugins-2026-11-29.md)

## Waveの浮動PropertiesとScript Routine

- `Layer Study.pro` のWave Part 1を展開し、Chimeの浮動PropertiesでVariation 2をオンにした。選択中、Undo、Redo、保存と別起動での復元を両方式で確認した。保存した `Layer Host.sgp` は両方式で全バイト一致し、SHA-256は `6dc77213eae7518aacb658bccef21bc51137e54aed23a0955bffc95cc5fdedf9`。Reskia側のログでWave PropertiesのAppKitバッキング選択を確認した。証拠は `wave-*/wave-item-reskia/`。[Wave浮動窓の比較基準](macos-appkit-properties-2026-11-29.md#wave項目wave-trackの専用properties)
- `Timed Event Proof.pro` でScript Trackの空きと既存のRoutineを選び、空き状態で無効となるRoutineと時刻欄、既存項目で有効になるStart Timeを照合した。今回のF11は浮動Propertiesのバッキングを使った。Tickを96から97に変更し、Undo／Redo、保存、別起動で97の表示を確認した。保存した `Trigger Score.sgp` は両方式で全バイト一致し、SHA-256は `1bbba026f8c1a8ee4c5d45a8b588136d470419afb15e15834e244b2d59cd0ef6`。証拠は `timed-*/timed-reskia/`。[参照ダイアログの基準](macos-reskia-reference-dialogs-2026-11-29.md)

別起動後にPlay From Startから再生し、48 kHzの実機Core Audioを照合した。Waveは両方式とも48,000 Waveフレーム、Script Routineの素材は48,000 DLSフレームと12,719 Waveフレームを処理した。すべての試行で期限超過と外部コールバック欠落が0件だった。別のオフライン試験で0〜6,144 tickのWAVが両方式で全バイト一致し、入力ごとのSHA-256はWaveが `981ea6133e467d9db633bba6744a3767e27a4dd0f6760919e33ee33290ed231f`、Script Routineが `f4147f193f1afd2cb42f8c6d20818b8e9bfcf4f08b62177a09d1cf1678039d2d`。証拠は各ケースの `audio/` と `audio-check.log`。

## 実機の等倍と倍率往復

EV2785の論理1920×1080 ptを保ち、試験プロセスの実行中だけCoreGraphicsのアプリ専用設定で1920×1080 pxと3840×2160 pxを切り替えた。`Windows Focus Baseline.pro` の日本語UI、900 ptの窓で、従来経路の等倍と、Reskia経路の2倍→等倍→2倍を比較した。メニューの294×469 ptと位置が保持され、押し直し、Esc、倍率復帰後の拡大でVelocityを引き続き操作できた。Reskia側のメニューバッキングは588×938→294×469→588×938 px、メインの描画領域は1800×1190→900×595→1800×1190 pxだった。表示メニューは経路を切り替えた等倍の137,886画素と、倍率往復前後の2倍の551,544画素が各比較で全数一致した。保存データは入力と同じで、ディスプレイは試験開始時の2倍へ復帰した。証拠は `scale/`、`scale-check.log`、`scale-pixels.txt` と `display-modes.txt`。

## 再開地点

標準アラートの描画経路を確認した。次はCount StudyからAboutを開き、クラシック窓の配色・枠・ボタンに揃えた状態で、今回のAX値、クリック範囲、ReturnとEscの挙動を照合する。追加の入力状態とドロップダウン、ホストが作る汎用プラグイン窓、アプリが採取するドラッグ像には個別の受入が残る。等倍と2倍で別の画面も代表確認し、倍率が異なる同時接続の画面間の移動を個別に扱う。Helpの連続スクロールと比較計時、展開候補全体の描画経路と既定切替を再判定する。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md) · [移行計画](../plans/macos-reskia-remaining-rendering-plan.md#進捗)
