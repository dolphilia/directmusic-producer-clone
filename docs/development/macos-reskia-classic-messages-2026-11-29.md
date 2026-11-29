# 標準アラートのクラシック表示と取消し

既定および親付きの標準メッセージ窓に、既存のクラシック警告で使う明るい本文、フッター、ベベル、警告アイコンとボタンを適用した。既定ボタンの外枠、フォーカスの点線、押下時のベベルと文字の位置を描く。JUCEが決める本文の折返し、ボタン位置、並び、戻り値とフォーカス処理を使う。外観は両描画方式で共通で、Reskiaが有効ならAppKitバッキングを使う。[生成と描画](../../apps/desktop/src/appearance/ProducerLook.cpp) · [前回のアラートの描画経路](macos-reskia-appkit-alerts-2026-11-29.md)

両構成のarm64 ReleaseでCTest各159件成功。候補は署名検証後にZIPから別ディレクトリへ展開した。展開した実行ファイルのSHA-256は `0307c24971abd030f23b79e30c48e374adee7cb9b7c1dfcb4a90aabf071728e1`。英語1280 ptの `Count Study.pro` と `StylePlayer Proof.pro`、日本語900 ptの `Windows Focus Baseline.pro` をRetina 2倍で使った。各方式で同じ候補と別のProjectコピーを使い、`PRODUCER_APPKIT_RESKIA_FRAME` で提示を切り替えた。候補・ソース・素材のハッシュ、ビルド、手順、画像とログは外部ディスクの `scratch/reskia-generic-instrument.7kjBVz/` にある。

## Aboutと保存確認

- `Count Study.pro` からAboutを開き、ReturnとEscでそれぞれ閉じた。旧候補から画面位置、470×232 ptの窓とAXのテキスト・OKの位置を保持した。新しい外観で、従来経路とReskiaの通常状態は比較領域344,312画素が全数一致した。押下状態では344,307画素が一致し、残り5画素も最大1階調差。新規Projectの名前欄への入力をEscで取り消し、元のSix Eightと入力ファイルを保持した。証拠は `standard-*/en-reskia/` と `alert-pixels.txt`。
- `StylePlayer Proof.pro` でStylePlayer MenuからAboutを開き、Escで親ダイアログへ戻った。閉じた後の操作対象とAXコントロールを照合した。Reskia側のログでは親付きのメッセージ窓のバッキング選択を確認した。証拠は `instrument-*/style-reskia/`。
- `Windows Focus Baseline.pro` のEditPositionにノートを加え、Command＋Shift＋Nで「Unsaved changes」を開いた。前回の展開候補と今回の修正前候補では、Escの後に新規Projectの入力へ進んだ。JUCEの生成処理で「Cancel」が既定アクションとして先頭になり、最後の「Discard」にEscが割り当てられることを確認した。アプリの生成後処理で明示された取消しボタンにEscを割り当て、他のショートカットとボタンの配置・戻り値を保持した。修正後は両描画方式でEscとReturnが取消しとなり、EditPositionを保持した。UndoしてSaveしたSGPは入力と全バイト一致した。旧候補の再現は `scratch/reskia-classic-messages.F9C4lG/` の `old-escape-result.log` と作業コピー、今回の試験は `dirty-*/tree-reskia/`。[取消しキーの扱い](../../apps/desktop/src/appearance/ProducerLook.cpp#L69)

## ホストの汎用プラグイン窓

`juce::GenericAudioProcessorEditor` を使う窓にはホストのクラシックLookAndFeelを指定し、クライアント領域をReskiaからAppKitへ提示する。プラグインが提供するエディターはプラグインの描画経路を使う。[プラグイン窓の描画切替](../../apps/desktop/src/appearance/PluginInstruments.cpp#L135)

以前の合成VST3 `Producer Routing Probe` は専用エディターを持たない。署名を検証した試験コピーをユーザーの標準VST3フォルダーへ一時配置し、`Rack comparison.pro` の作業コピーに保存された参照先をそのパスへ向けた。英語1280 pt・Retina 2倍で、PChannel 1の割当から428×153 ptの汎用窓を開いた。BypassのOn、Offへの復帰、窓を閉じた後の割当一覧を両方式で照合した。比較した3状態のAXは全バイト一致し、通常のクライアント比較領域は183,060画素中182,016画素が一致した。Reskiaのログに汎用窓のAppKitバッキング選択がある。試験直後にVST3を標準フォルダーから回収した。証拠は `instrument-*/plugin-reskia/`、`generic-pixels.txt` と `plugin.sha256`。パラメーターを書き換えて別起動し、保存した状態を復元する試験は今後の受入に残す。[音源の既存受入](plugin-instruments-2026-11-22.md)

入力から作った別の音声試験用ProjectをPlay From Startで再生した。両方式で48 kHzの実機Core Audioに非ゼロ出力があり、レンダー期限超過と外部コールバック欠落は各0件だった。0〜3,072 tickのオフラインWAVは96,000フレームで全バイト一致した。先頭のVST3区間の周波数は約531.01 Hz。WAVのSHA-256は `b3ac4933a6b7efdfc7f62cc31937f76d5326658749bfa36bf499c170b44ef9f1`。証拠は `instrument-*/plugin-reskia-audio/` と `generic-audio*.{log,txt}`。

## 描画面の強制失敗と再開地点

同じ展開候補を `PRODUCER_RESKIA_TEST_SURFACE_FAILURE=1` で起動した。AppKitバッキングと標準メッセージのラスタで強制失敗が報告され、JUCEへの切替後もクラシック外観、AboutのReturn／Escと、新規Projectの入力・取消しを確認した。証拠は `forced-standard/`。通常の比較と強制失敗を分けて保管した。

次は `Layer Study.pro` でTreeのChimeを掴み、禁止位置と受け入れ位置へ動かしたときのドラッグ像の生成と最終提示を切り分ける。AudioPathの効果セル、Helpの連続スクロール、展開候補全体の経路と既定切替を引き継ぐ。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
