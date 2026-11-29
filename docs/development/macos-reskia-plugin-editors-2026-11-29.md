# プラグインの汎用エディターと専用画面

`Rack comparison.pro` と `Three instruments.sgp` の別コピーで、PChannel 1のVST3を検証した。PChannel 2のDLSMusicDeviceとPChannel 3の対照は元の構成を使った。英語1280 pt・Retina 2倍のAppKit窓で、JUCE描画とReskiaからAppKitへ提示する方式を比較した。候補、署名、試験入力、画像、AX、ログ、再現スクリプトは外部ディスクの `scratch/reskia-plugin-editors.YgOiZu/` にある。[プラグインの初回受入](plugin-instruments-2026-11-22.md) · [先行の汎用エディター比較](macos-reskia-classic-messages-2026-11-29.md#ホストの汎用プラグイン窓)

## Bypassの保存と再演奏

前回の署名済み展開候補を照合して使った。実行ファイルSHA-256は `113261fbf2d637ff7205f0c54620a754c138622d5d25877f5d3eddd66122d046`。`Producer Routing Probe` の汎用画面でBypassをOffからOnへクリックし、閉じると割当一覧のOpen Editorへフォーカスが戻った。割当窓も閉じてCommand＋Shift＋SでProjectを保存した。別プロセスで同じエディターを開くとOnが選択されていた。保存した `pvst` のPChannel 1の状態は両方式で一致した。

0〜3,072 tickのオフラインWAVは両方式で全バイト一致した。SHA-256は `89e94851b8ffbd10d053bebca392fa4fb440ba06082afe029ac3431b00748664`。Offの基準で約531 Hzが鳴る最初のVST3区間はOnで無音になり、DLSと対照の比較区間は基準と全バイト一致した。別起動の48 kHz Core Audioコールバックでは両方式で260,970非ゼロフレームと自然終了を確認し、期限超過・外部コールバック欠落は各0件だった。証拠は `state-bypass-{legacy,direct}/` と `verified-bypass.txt`。[前回の展開候補](macos-reskia-tree-help-input-icons-2026-11-29.md)

## 水平スライダーのクラシック描画

汎用エディターの連続パラメーターで、JUCE既定の丸いスライダーが表示されることを確認した。ホストの共通LookAndFeelの水平スライダーを、既存のDLSや配色欄と同じクラシックな溝と矩形のつまみにした。つまみ中心の位置、値への変換、クリック・キー操作は既存のSlider処理を使う。専用のLookAndFeelを持つWave・DLS・配色欄は個別の実装を使う。[共通の水平スライダー](../../apps/desktop/src/appearance/ProducerLook.cpp)

連続値を持つ合成VST3 `Producer Parameter Probe` と、固有の配色と編集コントロールを持つ `Producer Editor Probe` を、製品と同じJUCE submoduleから外部作業領域に構築した。どちらもMIDIを受けて531 Hzの確認音を生成する。前者の `Probe Level` はホストの汎用画面、後者の `Probe Level` はプラグイン自身の専用画面で設定する。出自、ソース、ビルド、バイナリのハッシュは `plugin-source/`、`plugin-build.log`、`plugin-fixtures.sha256` に記録した。プラグインは署名を確認して標準のユーザーVST3フォルダーに試験時だけ配置した。

## 更新したarm64配布候補

通常とReskia構成のarm64 ReleaseでCTestは各159件成功。署名を確認したZIPは `2c8def7c37129cd775e43c013bfe9f861ec601d30b6821fc41d6895c7c563069`、展開した実行ファイルは `664967edb4fce82301ab8053ee06405e2d4028899fb64d615d3a0393ac41a45d`。元のProjectは同じ素材から複製し、PChannel 1だけを試験に使うVST3へ、Scan・選択・Assignの通常操作で割り当て直した。

- 汎用画面は `(471,343,428,153)` pt、スライダーの操作領域は `(601,381,168,20)` ptで一致した。溝とつまみを含む14,448画素は初期値と変更後の両状態で一致した。窓全体では文字の輪郭を含む画素差があった。`Probe Level` の表示値を0.20から0.65に変更し、閉じて保存して別プロセスで0.65が復元された。クリック直後の汎用SliderのAX内部値は0.6666667、別起動時は0.65だった。プラグイン自身が返す表示値、保存状態、PCMを照合した。ログに汎用窓のReskia用AppKitバッキング選択がある。
- 専用画面は `(475,341,420,156)` pt、`Probe Level` は `(493,435,380,34)` ptで一致した。プラグインが描く紺色と金色の領域、数値入力、開閉と割当一覧のOpen Editorへのフォーカス復帰を確認した。専用画面の比較領域21万画素で画像差は429画素、最大RGB成分差は6。0.65にした値は保存と別プロセスで一致した。Reskia試行のログにはホストの割当窓へのAppKitバッキング選択があり、専用画面はプラグインの描画で表示された。
- 両プラグインの保存状態と0〜3,072 tickのオフラインWAVは両描画方式で一致した。WAVのSHA-256は `20b572d6bfea2017ff74e6bb6880e902c5688f76c3a2b7583fbb3429967cc561`。531 Hz区間の振幅は0.20の基準に対して3.25倍で、DLSと対照の区間は基準と全バイト一致した。実機のCore Audioは48 kHz。別起動後に再生・停止を行い、各試行の非ゼロ出力、停止後のピーク0、レンダー期限超過と外部コールバック欠落各0件を確認した。

証拠は `classic-{parameter,dedicated}-{legacy,direct}/`、`verified-results.txt`、`parameter-pixels.txt`、`dedicated-pixels.txt`、`application-backed-results.txt`。試験用VST3はケースの作業領域へ回収した。再試験では同じ`classic.zip`を作業領域に展開して `classic.app.path` を更新し、`installed.zsh` から `probe-final.zsh` を `parameter` または `dedicated` で起動する。`verify-plugin.py` は保存したPChannel状態、対象外の発音区間、両方式のPCMを照合する。
