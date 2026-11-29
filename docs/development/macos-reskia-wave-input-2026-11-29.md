# Waveの入力欄とタブのアルファマスク

Wave Track編集画面のVariation Lock・Part PChannel・Part Volume・Part Variationsの文字、選択、キャレットを共通のReskia入力描画へ接続した。Wave文書のSample／LoopとPCM Editで使う入力欄も同じ経路に接続した。入力値の検証、適用、取消し、Waveのデータと履歴は既存の処理を使う。[Wave文書](../../apps/desktop/src/editors/WaveEditor.cpp#L443) · [Wave Track](../../apps/desktop/src/editors/WaveEditor.cpp#L1216)

変更前の展開候補でWave Track編集画面を開くと、タブの影が求める画像アルファでのクリップで実行ログに `image alpha clip` が出て、フレームがJUCEで再描画された。入力欄の接続に加えて、Reskiaでアルファ画像からクリップ用のシェーダーを作成し、既存のタブの影を適用できるようにした。クリップが参照する画素はReskia側が所有し、JUCEが作る影のマスクのアルファと変換を受け渡す。[Reskiaのアルファクリップ](../../apps/desktop/src/appearance/ReskiaRaster.cpp#L173) · [タブの影の呼出し元](../../third_party/JUCE/modules/juce_gui_basics/lookandfeel/juce_LookAndFeel_V2.cpp#L2404)

通常構成とReskia構成のarm64 ReleaseでCTest各159件成功。署名を検証した最終ZIPのSHA-256は `4c12bb9213fdf1dc6b0f5113a988b3b1885e1ac96669f7300ba0e6bfcc45ee78`、その展開実行ファイルは `ab8f22f3be472ac0ae57373141eef21b736e6b4f564fdc609aa6de0dec33a297`。ベースコミットは `d9ecc76d24957baf4ba44a608b47870a14746811`。外部ディスクの `scratch/reskia-wave-input.hqOQ2l/` に、候補と入力のハッシュ、構築ログ、実機の画像・AX・音声を保管した。[入力欄の前回受入](macos-reskia-container-input-2026-11-29.md)

## 比較素材

`BandProject.pro` と `Band Host.sgp`、DLS、Band、Waveを[Variation Lockの先行受入](reconstruction-r4-wave-auto-variations-2026-11-11.md)の入力から複製した。現行アプリで旧素材を保存するとWaveのループ参照キャッシュ `wvcu` が4件生成される。先に同じ形式で保存し、試験開始時点のロック・モード・履歴引継ぎを元の値へ戻した。この作業コピーは、保存時のキャッシュ生成とVariation設定のUndo／Redoを個別に確認するために使用した。元の試験素材と新しい作業コピーの照合は `normalized.sha256` と `track-baseline-direct/edit/`。

## Wave Trackの操作と画面

英語・1280 pt・Retina 2倍で、同じ展開候補と別々の作業コピーを両方式で開いた。Wave Track 5でPChannel 4、Volume −300、Variations 3、Lock 17を仮入力した。Lockの選択をAXで読み取り、右矢印でキャレットを表示し、Escで4欄の初期値を取り戻した。Lock 12とPersist SelectionをApply Settingsで確定した。Wave Track 6はRandom Rowを開いて選び、Lock 12をReturnで確定した。

設定の確定・Undo／Redoの都度に保存したRIFFを、比較素材の波形トラックヘッダーと独立に照合した。最初の確定はTrack 5のロックと履歴引継ぎ、次の確定はTrack 6のロックとモードだけに反映された。Undoの値、Redo、別プロセスでの2トラックの設定が両方式で一致した。証拠は `track-alpha-{legacy,direct}/` と `wave-verified.json`。

更新後の通常表示では、Volume・PChannel・Variations・Lockの入力描画をAppKitバッキング上のReskiaとして記録した。この操作で観測したフレームのJUCE再描画と暗黙のJUCE合成は各0件だった。JUCEとの画像比較で、タブの形と影の見える位置、入力欄の矩形、選択、ボタン・タブのAX位置を照合した。タブを含む47,840画素のうち6,158画素、Lock選択時の30,624画素のうち155画素が異なった。目視で主に影の濃淡と文字の輪郭に差が見えた。`tabs-pixels.txt`、`lock-pixels.txt`、各方式の `tabs-crop.png` と `runtime.log` を参照。

## Wave文書のSample／LoopとPCM Edit

同じ候補と別々の作業コピーでTreeから `Stereo` を開いた。波形の右クリックメニューからWave Toolsを開き、Sample／LoopでFine tuneを0→7、PCM EditでPCM volumeを100→85に仮入力した。両方でCmd+Aの選択を記録し、Escで開始値に戻した。対象欄のAXの値・有効状態・矩形が両方式で一致し、各試行前後の素材5ファイルも一致した。通常のReskia表示ではAppKitバッキングに直接描画し、観測したJUCE再描画と暗黙のJUCE合成は各0件だった。`doc-alpha-{legacy,direct}/edit/` と `doc-fields-ax.diff` を参照。

## Auto選択の試聴と書き出し

両トラックをLock 12にしたまま、実機Core AudioでAutoの初回・停止後の再演奏・別プロセスでの初回を確認した。48 kHzのWave出力を観測し、Variation 1のピークは約0.183、Variation 2は約0.355だった。外部コールバックの欠落とレンダー期限超過は全6試行で各0件。再生中に0〜6,144 tickの範囲WAVを6本保存した。初回と別プロセスはVariation 1に固定したリファレンス、停止後の再演奏はVariation 2に固定したリファレンスと全バイト一致した。リファレンスはPartの許可マスクだけを変えた別コピーから書き出した。各WAVはステレオ16-bit・48 kHz・192,000フレーム。実機コールバックとは個別に照合した。ハッシュと計測は `references.json` と `wave-verified.json`。

## 展開候補の回帰

同じ展開候補に `PRODUCER_RESKIA_TEST_FRAME_FAILURE_ONCE=1` を指定して `Meter Study.pro` を起動した。明示ログ付きのJUCE再描画が1回発生し、同一プロセスでReskiaのバッキングに復帰した。再生中のOutput StatusでPChannel 5をF2で開いてEscで戻り、続けて `Keyboard Probe` に変更した。ボタンへのフォーカス復帰と、再度F2で開いた欄に改名後の値があることを確認した。証拠は `recovery-events.txt` と、外部ディスクの `scratch/reskia-output-channels.osiEdD/wave-alpha-recovery-direct/focus/`。保存と別起動を含む復帰試験は[先行候補の記録](macos-reskia-container-input-2026-11-29.md)を引き継ぎ、最終候補で再試験する。

同じ展開候補の範囲WAV 9ケースを、旧経路とReskia／AppKitで再実行した。全18本が先行候補の対応するWAVと全バイト一致し、素材ハッシュも前後で一致した。候補・リソース・ソースのハッシュは `alpha.sha256` と `source.sha256`、再現条件とWAVのハッシュは `integrated-audio/comparison.json`。全画面の統合受入と異なる倍率の物理ディスプレイ間の移動を、既定切替の再判定に引き継ぐ。

## 次に着手するStyle Settings

同じ展開候補で `Style Designer Study.pro` を起動し、`Heartland Study` のStyle Settingsを開いた。Tempoの112.000→116.125を選択し、Escで112.000に復帰した。作業コピーの入力ハッシュは操作の前後で一致した。画像、AX、ハッシュ、実行ログは `style-next/style-reskia-baseline/edit/`。次は [StyleFormの標準入力欄](../../apps/desktop/src/editors/StyleEditor.cpp#L101) を共通のReskia文字描画に接続し、この画面で確定と履歴、保存・別起動を比較する。
