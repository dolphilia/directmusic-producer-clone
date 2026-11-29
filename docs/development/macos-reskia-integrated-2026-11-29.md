# Reskia／AppKit配布候補の統合比較

子文書のドロップ回帰を修正したarm64 Releaseを、アドホック署名したZIPから展開して比較した。ソースは `d9ecc76d` と移行の作業差分。通常構成とReskia試作構成は各159件のCTestに成功した。展開先では `codesign --verify --strict --deep` に成功した。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/appkit-documents/` にある。[移行計画](../plans/macos-reskia-rendering-migration-plan.md) · [子文書と配布候補の構成](macos-appkit-documents-2026-11-29.md)

| 比較対象 | SHA-256 |
| --- | --- |
| 配布候補のZIP | `17346016a9ec6640f2c2b47231bb0d2d15bf2c9154883c8388a3c7374d3f0d16` |
| 展開後の実行ファイル | `693355720db822b8d414e5a93c68fb0e965bd720d5f04776749e459d2cdd535c` |
| 展開後の `libreskia.dylib` | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 移行前の `JUCE Baseline.app` の実行ファイル | `ff686ae2fd1368589fee1c72aa0caeb0074f8299da846ba80f9a09cdaac6fcc4` |

移行前の基準には `d9ecc76d` と、着手時点の鍵盤カーソル修正を含む保存済みバンドルを使った。署名検証とハッシュは `distribution-smoke/verify.log`、`distribution-smoke/release.sha256`、両構成のCTestは `ctest-{juce,reskia}-drop.log` を参照。[移行前の比較基準](macos-reskia-sequence-2026-11-29.md)

## オフラインWAVの統合比較

R7の統合受入で用いた9件のProjectを、それぞれの方式用に複製した。展開した候補を `PRODUCER_APPKIT_WINDOWS=0` と `=1` で起動し、両方で `PRODUCER_RESKIA_CONTROLS=1` と `PRODUCER_RESKIA_EDITORS=1` を指定した。別のコピーは移行前の基準ビルドで起動した。各プロセスに専用の `--ui-settings` を渡し、`--open` でProjectを開き、`--export-audio`、`--export-begin 0`、表の `--export-end`、`--smoke-test` で範囲WAVを書き出した。[R7の比較素材と旧記録](reconstruction-r7-distribution-2026-11-12.md)

| ケース | 入力の所在 | 終端tick | フレーム数 |
| --- | --- | ---: | ---: |
| Bandの追加前 | `r7-band/input` | 6144 | 192,000 |
| 外部DLSを参照するBand | `gui05b-playback/input` | 3072 | 96,000 |
| S1 | `r7-frame/input` | 6144 | 192,000 |
| S2 | `r7-gui/ranges/s2-stage` | 3072 | 192,000 |
| S3 | `r7-gui/s3-input` | 3072 | 96,000 |
| S4 内蔵Style | `r7-gui/ranges/s4` | 6144 | 192,000 |
| S4 外部Style | `r7-gui/ranges/s4` | 6144 | 192,000 |
| S5 | `r7-s5/input` | 3072 | 96,000 |
| S6 | `r7-s6/input` | 3072 | 96,000 |

9件すべてで、3方式のWAVがファイル全体で一致した。すべてステレオ16 bit PCM、48 kHzで、非ゼロのサンプルを含む。S5とS6は11月12日の参照WAVとも一致した。ほかの7件の参照WAVとの差は、今回採取したWAVが移行前の凍結ビルドでも一致するため、今回の描画・窓管理の変更に先立つ。S2で当初使った終端6144 tickでは、この入力のテンポで384,000フレームになった。最終比較の3方式には同じ3072 tickを指定した。入力名、出力ハッシュ、形式、フレーム数とS2の初回比較は `integrated-audio/comparison-with-baseline.json`、作業コピーのハッシュと出力ログは同ディレクトリのケース別フォルダーにある。

音声コールバックは子文書の比較で別に採取済み。Velocityの再生・停止では両方式とも非ゼロ346,808フレーム、ピーク0.03793909、期限超過と外部コールバック欠落は各0件だった。[実機Core Audioの記録](macos-appkit-documents-2026-11-29.md#音声と残件)

## 配布候補のウィンドウ操作

両方式を900 pt幅、Retina 2倍、日本語で起動し、`Windows Focus Baseline.pro` を開いた。Velocityの表示中にEditPositionを別文書として開き、重ねて表示した。EditPositionのタイトルドラッグで右下へ移動し、境界のドラッグで幅と高さを縮めた。左右整列後に両文書が表示され、前面表示とTransportの対象はEditPositionだった。ネイティブの全画面ボタンで両方式が1920 × 1080 ptになり、Transport対象を保持した。子窓を縮めた直後と全画面の取得画像ではAppKit側の子窓に灰色の縦横の帯が見えた。JUCE側の取得画像には帯がなかった。全画面の解除とメイン窓の最小化・復元は追試する。

試験対象の全8ファイルは両方式でアプリ終了後も全バイト一致した。`window-regression/{juce,appkit}/` に全画面中の `full-screen.json`、起動時の `start.png`、`before.sha256`、`after.sha256`、`runtime.log` を保存した。Projectと開いた2文書の入力ハッシュは子文書の比較と同じ。[入力のハッシュ](macos-appkit-documents-2026-11-29.md#候補と入力)

## AppKitの描画修正

埋め込んだJUCEビューをレイヤーなしで同期描画する試作では帯が消えた。この構成では子窓の操作項目がアクセシビリティツリーから消え、座標による子窓操作も自動試験で失敗した。採用する変更ではメイン窓・浮動窓・子窓のバッキングレイヤーを保持し、レイヤーの非同期描画を無効にしてAppKitの描画タイミングに揃えた。Reskiaのラスタ処理と文書の入出力経路は従来の共通処理を使う。[AppKitの窓](../../apps/desktop/src/appearance/AppKitWindow_mac.mm) · [子文書のビュー](../../apps/desktop/src/appearance/AppKitWorkspaceView_mac.mm)

修正後のarm64 Releaseは通常構成とReskia試作構成で各159件のCTestに成功した。再署名してZIPを展開し、署名検証を通した。証拠は `window-regression/layer-display/`。ZIPのSHA-256は `f2c009ce1c805a5e19fd73774922992bc1c70eae41d786bbc76ee3f48561d631`、展開後の実行ファイルは `8a6208e968db5fb5b552bd527db22627e950a8caa4841322677d72291e897f36`。

- 同じ入力と900 pt・Retina 2倍・日本語で子窓を重ねた。2倍画像の座標 `(900,286)`→`(980,366)` でEditPositionを移動し、右下の境界 `(1732,1135)`→`(1502,1015)` で縮めた。帯は再現せず、両文書の描画とアクセシビリティ項目を確認した。左右整列からネイティブの全画面へ切り替えた後も帯は再現しなかった。全画面でEditPositionのタイトルをクリックすると前面表示とTransport対象がそろって切り替わった。全8ファイルの入力ハッシュは操作の前後で一致した。
- 同じ展開候補でVelocityのタイトルをクリックしてから、開始位置から再生し、ツールバーで停止した。実機Core Audioの48 kHz出力で非ゼロ226,163フレーム、ピーク0.03793909、期限超過と外部コールバック欠落は各0件。全画面の寸法・再生診断は `appkit/full-screen.json`、描画経路は `appkit/runtime.log` を参照。
- 修正後の展開候補でも、JUCE窓・AppKit窓で9件の書き出しをやり直した。18本すべてが上の移行前ビルドの出力と全バイト一致し、各作業コピーの入力ハッシュを保持した。入力のハッシュ、実行ログ、出力の比較表は `integrated-audio/` と `integrated-audio/comparison.json` にある。

通常表示の子窓には、JUCE側では窓枠の外にドロップシャドウがあり、AppKit側は窓枠の位置で終わる。クラシックなタイトル帯、境界リサイズとフォーカス切替は両方式で確認した。メイン窓の最小化ボタンと前面化は診断用コピーで操作したものの、Dock上の最小化状態を取得できなかったため、復元の往復は未確認とした。`minimise/` の `before.sha256` と `after.sha256` は一致した。

同じ候補で `Layer Study.pro` を別コピーで開き、日本語・1280 pt・Retina 2倍でWave Part 1を展開した。時間軸を7回拡大してから、Chime.wvpを2倍画像の `(170,270)`→`(2160,453)` にドラッグした。レーンへの配置と3.500秒の表示を確認し、Command+Zで取消した。入力は全バイト一致した。`wave-preview/runtime.log` はレーンと項目のReskia描画を記録した。配置ガイドはドラッグ中の画面または描画ログから追試する。

## macOSの入力とウィンドウ状態の追試

既存の `--monitor-probe` でOSの窓状態とWaveのドラッグ通知・描画を確認できるようにした。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/gui-state-evidence/`。初回の診断バンドルの実行ファイルSHA-256は `8c4879fd11efc7c8251c8f76da97820d8bc0cdf738ed3963cb835a17e9bb760e`。通常構成とReskia構成のarm64 Releaseで各159件のCTestが成功した。[診断引数](building.md#診断引数)

- 900 pt・Retina 2倍・日本語で `Windows Focus Baseline.pro` を両方式で開いた。メイン窓のネイティブ最小化ボタンで `mainWindowMinimised` が真、`mainWindowKey` が偽になった。アクセシビリティの［Raise］で最小化が偽、キーボード入力対象が真に戻った。両方式で元のウィンドウ座標と寸法 `(45,25,900,623)`、VelocityのTransport対象、8入力ファイルのハッシュを保持した。証拠は `frame-{juce,appkit}/{minimised,after-raise}.json` と両側のハッシュ。AppKit側はネイティブ全画面に入った後、修正前のControl＋Command＋Fでは全画面状態が継続した。`frame-appkit/full-after-shortcut.json` を参照。
- `Layer Study.pro` で前項と同じドラッグを、JUCE窓・JUCE描画とAppKit窓・Reskia描画の両方式で実行した。解放時の配置位置は両方式とも3.500秒で、Undo後も入力ハッシュを保持した。両方式で `waveDropMoves`、`waveDropValidMoves`、`waveDropPreviewPaints` はすべて0。自動操作は、アプリがドラッグ途中の移動通知を受け取る前に配置確定まで進んだ。`wave-{juce,appkit}/live.json` とハッシュを参照。実機でガイドを照合する際は、押したままWaveレーン内を複数回移動させてから解放する。
- IMEで「日本後」と「にほんご」の候補切替を確認した。macOSの範囲撮影を試すと名前欄の変換が確定し、アプリ単体の画像には候補一覧が含まれなかった。`ime-juce/` と `ime-capture-trial/` は変更を破棄して閉じ、元の `Capture Notes.sgp` のハッシュを保持した。

### 展開候補での全画面復元とIME入力位置

macOSの［表示］メニューに、全画面の開始・解除を切り替える項目とControl＋Command＋Fを追加した。JUCE窓とAppKit窓の双方で、現在のメイン `NSWindow` の全画面操作を呼ぶ。通常構成とReskia構成でarm64 Releaseをビルドし、CTestは各159件成功した。`gui-state-evidence/final/` のZIPを展開し、署名を検証した。ZIPのSHA-256は `5caefef0938cfdb63c8186b9ca7629b0cdbf9b0fc5042dfcb3f3511991f7c4a6`、実行ファイルは `524370d1bf25629c390594e4b9189465722aeaba581228398d8542734d52ad69`。ソースと固定JUCEの記録は `source-*`、`source.sha256`、`juce-head.txt`、署名とバンドルのハッシュは `verify.log` と `release.sha256` を参照。

- 同じProjectでVelocityとEditPositionを左右に整列し、EditPositionを手前にした。JUCE窓とAppKit窓の両方で［表示］→［フルスクリーンにする］から1920 × 1080 ptに切り替え、メニューが［フルスクリーンを解除］に変わった。Control＋Command＋Fで元の900 × 623 ptのフレーム、作業領域、EditPositionのTransport対象、現在位置、ズームとスクロールを保持した。続けてネイティブの最小化ボタンから［Raise］で戻り、OSが報告する最小化・キーウィンドウの状態と元のフレームを確認した。各入力8ファイルは全バイト一致を保持した。`final/frame-{juce,appkit}/` に各状態のJSONと入出力のハッシュを保存した。
- `Capture Notes.sgp` の名前欄で日本語の変換中の文字列を「日本後」とし、`NSTextInputClient` が返す矩形を照合した。JUCE窓で共通部品だけを切り替えた2試行では、窓 `(507,155,410,410)`、変換中の文字列 `(565,226,24,12)` が一致した。Project Treeでセグメントを選択してからPropertiesを開く手順に揃えたJUCE窓とAppKit窓では、同じ窓の中で文字列は両方 `(568,226,24,12)` だった。異なる選択経路で生じた横3 ptの差は、揃えた手順では再現しなかった。すべてのコピーでSGPのハッシュを保持した。`final/ime-{juce,reskia,matched-juce,appkit}/marked-kanji.json` を参照。OSが別窓として描く候補一覧の画面上の位置は、変換を維持したまま観測できる方法で追試する。
- 最新の展開候補でも、9件を両方式で書き出した18本のWAVが直前の候補と全バイト一致した。直前の候補は移行前ビルドと全件一致している。再実行スクリプトは `final/replay-ranges.py`、入力・出力のハッシュは `final/integrated-audio/comparison.json` とケース別フォルダーに保存した。
- 同じ展開候補の `Windows Focus Baseline.pro` で、Velocityをツールバーから開始し、タイムラインを1段拡大して停止を確認した。MacBook Proの内蔵スピーカーを出力先とする48 kHzのCore Audioコールバックで、両方式の期限超過・外部コールバック欠落は各0件。手動停止のタイミングが異なり、非ゼロ出力はJUCEで31,117フレーム、AppKitで317,299フレーム。開始時のReskia Sequenceの画像は両方式で全バイト一致した。測定値は `final/core-audio-{juce,appkit}/after-play.json`、画像はそれぞれの `start.png` を参照。

### 押下中の鍵盤と残る実機試験の準備

上と同じ実行ファイルを対象に、`gui-state-evidence/final/manual-interaction/` にノート、CC、Wave、IMEの素材と起動用 `review.py` を用意した。起動ごとに `runs/` の新規ディレクトリへ試験素材を複製し、候補と素材のハッシュ、起動引数、画像、実行ログを記録する。対話試験では既存の `--monitor-probe` の記録も残る。`sequence-notes juce`、`sequence-cc reskia`、`wave appkit`、`ime appkit` の4ケースで起動・画像採取・終了を確認し、入力は全バイト一致した。配布候補のコードを使って確認した。元のProjectとファイルの出自は `manifest.json` と各ケースの `before.json` を参照。

```sh
python3 review.py sequence-notes juce --snapshot-delay-ms 45000
python3 review.py sequence-cc reskia --snapshot-delay-ms 45000
python3 review.py wave appkit --snapshot-delay-ms 45000
python3 review.py ime juce
```

JUCE窓の `EditPosition.sgp` を両描画方式で開き、日本語・900 pt・Retina 2倍で、ルーラーを `(825,253)`、白鍵を `(420,557)`、黒鍵を `(422,533)` の順にクリックした。黒鍵は押下を保持し、保持中に1倍画像を採取した。白鍵から黒鍵へ移っても時刻表示は2.947秒で、編集カーソルは4,528 tick、停止中のTransportは0 tickを保持した。黒鍵と挿入矩形を含む領域の計650画素は2方式で完全一致した。実機の試聴はJUCEで非ゼロ86,081フレーム、Reskiaで86,585フレーム。元のファイル一式はどちらも全バイト一致した。採取時刻、実行ログ、比較画像と画素比較は `held-keyboard-timing.json`、`held-keyboard-comparison.json` と各試行ディレクトリに保存した。

macOS標準の範囲撮影パネルは取得できたが、操作パネルと選択範囲は別の画面として扱われ、現在の自動操作では浮動Propertiesと候補一覧を含む選択範囲を指定できなかった。候補一覧の外形は、変換状態を保って画面を範囲撮影できる手順で追試する。[macOSの範囲撮影](https://support.apple.com/en-euro/guide/mac-help/mh26782/mac)

## 初回の配布判定

試作候補の既定切替は保留。先行段階の通常入力によるドラッグ中のEscと描画切替の保留、日本語IMEの独立候補一覧の位置、Waveドロップ中のガイドを実機で確認する。全画面解除と最小化・復元は展開候補で両方式の往復を確認した。ボタン押下中の外観は、採取時刻を指定する診断候補で両方式を確認した。候補一覧は入力欄と候補を同時に観測できる経路、ドラッグは押下を保ったまま複数の移動やキー入力を送れる方法を使って追試する。素材・条件と各追試の手順は段階別の記録を参照。[Sequenceの記録](macos-reskia-sequence-2026-11-29.md) · [共通部品の記録](macos-reskia-controls-2026-11-29.md) · [Wave／DLSの記録](macos-reskia-wave-dls-2026-11-29.md)

| 残る実機操作 | 再試験の条件と証拠 |
| --- | --- |
| ノート・CCのドラッグ中の取消しと描画切替 | `EditPosition.sgp` とCC試験のコピーを使う。ドラッグ中にマウスを保持してEscを送り、解放後の選択、履歴、SGPを比較する。描画切替はマウス保持中にメニュー操作を行い、確定・取消し後に適用された方式と画像を記録する。 |
| 日本語IMEの候補一覧 | `Capture Notes.sgp` のセグメントをTreeから選んでPropertiesの名前欄へ進む。`nihongo`、Space、Space、候補移動の操作を両方式で揃える。変換中の入力欄とmacOSの候補一覧を同時に観測し、候補一覧の端と入力欄の位置を比較する。 |
| Waveの配置ガイド | `Layer Study.pro` のWave Part 1を展開する。Chime.wvpを押したまま空レイヤー内で動かし、背景色と縦の案内線を両方式で観測する。`--monitor-probe` の有効な移動通知とガイド描画が増えたことを確認し、ドロップ後の配置とUndoを照合する。 |

## Quartz入力による実機追試とAppKitの影

押下、途中の移動、Esc、解放をQuartzから個別に配送した。SequenceではmacOSの［表示］メニュー項目のアクセシビリティ操作を押下中に実行できた。ノートとCCのEsc、ドラッグ中の描画切替の保留、Escまたは解放後の切替を確認した。Waveの押下中の案内線、Propertiesの日本語IME候補一覧も非対話の範囲撮影で確認した。[Sequenceの追試](macos-reskia-sequence-2026-11-29.md#macosの入力経路でドラッグ中の取消しと切替を確認) · [Wave配置ガイドの追試](macos-reskia-wave-dls-2026-11-29.md#treeからのwave配置ガイドを押下中に照合) · [IME候補一覧の追試](macos-reskia-controls-2026-11-29.md#macosの独立した日本語ime候補一覧)

Waveの試験中、AppKitで配置する親窓と子窓の内側に灰色の帯が再現した。WindowServerが報告した12 pt幅の8枚の無名ウィンドウは、JUCEの2組のドロップシャドウと寸法・位置が対応した。AppKitの `NSView` に埋め込む前に、メイン窓・浮動窓・子窓のJUCEによる影の生成を止めた。メイン窓と浮動窓の影はホストの `NSWindow` が描く。修正後は同じWaveの表示と2文書を重ねた画面で灰色の帯が消え、12 pt幅の別窓も消えた。修正前後の画面とウィンドウ一覧を `native-wave-appkit.*/` に保存した。

修正後のarm64 Releaseは通常構成とReskia試作構成でビルドし、それぞれCTest 159件に成功した。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/native-shadow-fix/`。ZIPを展開して署名を検証した。ZIPのSHA-256は `b44e9571f614a5adda6631a59a4dbd578a0838c6bafb5178424469c966fe5f8b`、展開実行ファイルは `a932fa9b73fbd87d9c95132de5cd0bd917a824b696bce22aeaa8af1aa61534f2`。実機操作では署名と実行ファイルのハッシュを照合したローカルコピーを使った。

同じ候補の両方式で `Windows Focus Baseline.pro` からVelocityとEditPositionを開き、左右整列、1920×1080 ptの全画面と900×623 ptへの復元、ネイティブ最小化からの復元を確認した。AppKitでは重ねて表示した子窓の移動と境界リサイズを再試験し、画面とウィンドウ一覧を保存した。両方式で入力8ファイルのSHA-256を維持した。証拠はチェックアウトの `local/reskia-variation-reopen.n7Wv0x/` の `native-frame-juce.E7WQSC/` と `native-frame-appkit.QPCzAi/`。実機にはEV2785の1画面が接続されており、複数ディスプレイをまたぐ窓の復元はこの再試験では未確認。

### 最終候補の音声再試験

展開した候補で9件をJUCE窓とAppKit窓から書き出した。両方式の18本は、移行前ビルドと一致した直前候補のWAVと全バイト一致した。全件が非無音で、試験素材のハッシュも維持された。ケース名・範囲・チャンネル数・サンプル形式・フレーム数・SHA-256は `native-shadow-fix/integrated-audio/comparison.json` にある。

同じ候補の `EditPosition.sgp` を、JUCE窓・JUCE描画とAppKit窓・Reskia描画で再生した。AppKit側は［表示］からReskiaを選び、実際にCPUラスタが使われたことをログで確認した。両方式ともMacBook Proのスピーカーを使う48 kHzのCore Audioで非ゼロ62,189フレーム、レンダー期限超過と外部コールバック欠落は各0件。再生／停止ボタンで停止後のTransportも確認した。証拠はローカルの `native-frame-juce.E7WQSC/{playing,playback}.json` と `native-frame-appkit.C7tPNI/{playing,stopped}.json`。聴取と録音による音質の判定は、このコールバック測定とは別の検証になる。

## 最終の配布判定

このarm64候補の対象画面と1画面のmacOS実機条件で、Reskia描画とAppKitのウィンドウ管理を配布版の既定に切替可能と判定した。試作から残っていたドラッグ中の入力、Waveのガイド、独立したIME候補一覧、ネイティブ窓の復元を通常の入力経路で確認し、AppKitで見つけた灰色の帯は修正後の候補で解消した。配布候補の比較設定では両経路を選択でき、Sequenceの描画面作成に失敗した場合はJUCEに切り替わって編集と保存を継続できることも段階別の試験で確認した。[配布判断](../decisions/0007-desktop-reskia-appkit-release-readiness.md)
