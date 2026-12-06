# macOS既定ReleaseのJUCE描画退役検証

2026-12-06。macOS 15.8.3（24H241）、arm64。共有のAppKit文書ビューと独立子窓から、Reskiaの描画面とAppKitの入力を直接接続する。横・縦Timelineは製品側の座標、スクロール範囲、選択状態を使う。旧macOS製品の `juce_add_gui_app`、JUCE GUIの比較構成と描画・入力部品を削除した。保存済み設定には `juce_data_structures`、音声・MIDI・プラグインにはJUCE 9.0.5の音声系モジュールを使う。[完了計画](../plans/macos-juce-rendering-retirement-completion-plan.md) · [ホスト移行の記録](macos-juce-retirement-timeline-host-2026-12-06.md)

## 構成と署名済み候補

作業ディスク上の新規ディレクトリ `build/macos-juce-retirement-default.QNjOixUX/` で `macos-debug` と `macos-release` をそれぞれ構成した。出力先の実体はどちらもRTL9210B-CG。初回構成にReskiaの固定チェックアウト `b7e15639ead362c657bc63224b20539c536ae0b5` と同版のarm64ライブラリを指定した。両構成の全CTest 160件が通過した。別ディレクトリでcoreのみの構成も生成した。[DebugのCTest](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/macos-juce-retirement-release.lwH4IIxS/default-debug-ctest.log>) · [ReleaseのCTest](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/macos-juce-retirement-release.lwH4IIxS/default-release-ctest.log>)

Releaseをアドホック署名し、ZIPから新規展開した。展開バンドルの署名を `codesign --verify --deep --strict` で検証した。以下のハッシュを持つ同じ実行ファイルを操作・再生試験に使用した。[配布候補ZIP](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/macos-juce-retirement-release.lwH4IIxS/DirectMusic Producer macOS arm64.zip>) · [署名検証](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/macos-juce-retirement-release.lwH4IIxS/signature.log>)

| 対象 | SHA-256 |
| --- | --- |
| macOS arm64 ZIP | `1bd64cb0b720634c80a3ce6c9d6f32ce56c3d84d0dedac008336b34ee3c7d42e` |
| 展開した実行ファイル | `7c2586f8cb58f0c31bf131dab0078eff665dd4045e9d3125f201969a58498610` |
| 同梱Reskiaライブラリ | `5e9075b1ab3a0c1e3146657a2452bbba851fab225726787a265373db671dd10e` |

## GUI依存の監査

Releaseの実コンパイルコマンドで231翻訳単位すべてにコンパイラーの依存出力を取得した。Ninjaの依存台帳が不完全だったため、コンパイルと同じフラグでClangの依存一覧を再取得した。製品を同じリンク入力からリンクマップ付きで再リンクし、未stripのシンボルを採取した。再リンクと署名済み実行ファイルのコード領域はSHA-256 `d86bb35c898d31a233779d093ef050f0e8585804aa6436c23448abd4ca499052` で一致した。同梱Mach-Oは実行ファイルとReskiaの2本。GUI系ヘッダー参照、リンク入力、リンクマップ、シンボル、バンドルの名前と動的依存はすべて0件だった。監査は終了コード0。[監査結果](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/macos-juce-retirement-release.lwH4IIxS/audit/summary.json>) · [同梱Mach-Oの依存](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/macos-juce-retirement-release.lwH4IIxS/audit/bundle-dynamic-dependencies.json>)

## 表示と編集

- 横Timelineは共有・独立の両方式で `Curve Proof.sgp` の音符本体、両端、Velocityのヒットとドラッグを確認した。Escで取消し、確定後の保存・Undo／Redoをファイルのバイトで照合した。共有方式では2×→1×→2×と変え、1×で再取得した画面座標でも同じ音符をヒットした。`Keyboard Project.pro` では矢印で1,152→1,344 tickへ移動し、時間倍率0.375→0.46875→0.375、挿入と履歴、保存内容の別起動を確認した。New Fileで日本語を含む文字列を編集し、Escで横Timelineへフォーカスが戻った。
- 縦Timelineは `Vertical Integration.pro` で共有・独立のテンポ挿入、メニューのEsc、Propertiesからのフォーカス復帰、保存・Undo／Redoを確認した。両方式とも別起動した保存文書を48 kHzで再演奏して停止した。ページ送り再生では位置線の部分更新53回、信号がある25,598フレームと停止後のピーク0を記録した。
- 3トラックのAX選択状態、Rulerの選択と解除、文書バーの短押し・ページとキーボードを確認した。横バーは1行704 tick、末端3,552 tick。縦バーは1行19 pt、末端158 ptだった。
- `Layer Study.pro` で浮動TreeからChimeをドラッグした。横のLayer HostがWave文書の背後にあると保存値を保ち、前面に移してから同じ位置へ配置できた。Esc、Undo／Redo、保存と別起動を照合し、保存したSGPのSHA-256は先行受入と同じ `65fe79ddcf30122c9d4a58749e78aaeff72f89180f4d71589114d5b465b7b6bd` だった。縦Timelineでも配置、履歴、別起動を確認し、48 kHzの再演奏でWave 29,696フレームを記録した。
- 浮動PropertiesでLyricの時刻を編集して保存し、Undo／Redoと別起動の値を照合した。Propertiesの診断PNGは782×400 px。日本語1×ではParameter ControlのFlagsで無効な項目のクリックとTab、Spaceでの変更、Undo／Redo、保存と別起動を確認した。PChannel名欄では日本語入力ソースで変換を始め、Escで取消し、再入力した「日本語」を確定して別起動で復元した。試験後に入力ソースを復元した。
- Helpの「Pattern Editor and Part Displays」を開き、macOSの印刷パネルでA4・2ページのPDFを保存した。印刷後に入力Projectのハッシュを照合した。

## 48 kHz再生中の表示

`Vertical Integration.pro` を横・縦それぞれで開き、再生を継続したままズームと時間軸のスクロールを行った。横では時間倍率0.5859375→0.732421875、表示原点がズーム後265→スクロール後625 tick。縦では時間倍率61→76.25、表示原点がズーム後263→スクロール後647 tick。AppKit／Reskiaの位置線の部分更新は横68回、縦67回だった。横の診断PNGは2,522×1,340 px。どちらも停止後のピーク0、ルーティング欠落、外部コールバック欠落、処理期限超過は各0件だった。[横の計測](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/macos-juce-retirement-release.lwH4IIxS/cases/horizontal-live/live-transform.json>) · [縦の計測](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/macos-juce-retirement-release.lwH4IIxS/cases/vertical-live/live-transform.json>)

## プラグインエディター

英語2×で `Rack comparison.pro` の割当から、合成VST3のParameter Probeを製品の汎用面で、Editor Probeを専用AppKitビューで開いた。Probe Levelは汎用0.65、専用0.50。両方を閉じるとOpen Editorにフォーカスが戻り、検証用Projectは入力と全バイト一致した。一時配置したVST3は作業領域へ回収した。[VST3の来歴](macos-juce-retirement-plugin-probe-2026-11-30.md) · [エディターのAX記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/macos-juce-retirement-release.lwH4IIxS/cases/plugins/>)

合成AUの2素材を検証プロセス内で登録し、通常のScan・Assign・Open Editorから開いた。汎用画面でProbe Level 0.20→0.50、プラグインの専用Cocoaビューで0.20→0.60。両方で閉鎖後のフォーカス復帰、保存、別起動での復元、48 kHz再演奏と停止を確認した。書き出した0〜3,072 tickのWAVは素材ごとに先行受入と全バイト一致した。[AUの来歴](macos-juce-retirement-plugin-probe-2026-11-30.md#2026-12-02のau汎用面とcocoaビュー) · [汎用面](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/macos-juce-retirement-release.lwH4IIxS/cases/plugins/au-generic/>) · [専用面](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/macos-juce-retirement-release.lwH4IIxS/cases/plugins/au-custom/>)

## 完了判定

既定の署名済み展開Releaseで、構成・バイナリ監査、表示・操作、48 kHz再生中の表示の3条件を満たした。実画面試験24件とプラグイン4件の通過資料を、ZIP、署名、CTest、監査資料と同じアーカイブに保管した。検証ドライバーの初回失敗と追試は実行ログに残した。物理ディスプレイ間の移動、音響録音と聴取、物理Option＋Spaceは計画どおり機器を使う追試として引き継ぐ。[検証結果と保管台帳](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/macos-juce-retirement-release.lwH4IIxS/>) · [機器を使う追試](macos-juce-retirement-integration-hardware-2026-12-04.md)
