# Standardツールバーの縦表示再生方式

2026-11-30。`Vertical Segment Playback Display` の欄と一覧を `useNativeList()` で固定ReskiaとAppKitに接続した。横表示やSegment以外での無効状態と、Keyboard Follow／Page Turnを縦Timelineの表示モードへ渡す処理は既存のコマンドを使う。閉じた欄は専用NSView、候補は独立NSPanel。全窓診断PNGは専用欄が主窓に表示されているときにAppKitの階層から採取する。[Standardの入口](../../apps/desktop/src/Main.cpp) · [先行候補の操作](macos-juce-retirement-transport-combos-2026-11-30.md#次のコンボの比較元)

| 候補・素材 | SHA-256 |
| --- | --- |
| 旧欄・一覧の展開実行ファイル | `74bdca5fd8cde61b6a2ff00f15d78938902af7c2e58d2039028d55b2dc0037c4` |
| 専用欄・一覧の展開実行ファイル | `1f7489a6c7049fe93282d4be67eed8ca6e3d532c3122e81eb95dcc6a96e08e6b` |
| 専用欄・一覧のアドホック署名ZIP | `e5f805aa265cf71d8566f8f008fc219506aeff7f25fed6b5e10fa2ea2b9bd80b` |
| `Vertical Integration.pro` | `44fbbd02c3e0c9da78a108816b5e84401a44c4c09a8278740fea28904383e07b` |
| `00 Integrated Segment.sgp` | `53026e01d96981ea223283761fb2f72033f8b8a7c2fe2b176eee131f768ec015` |

標準Releaseの160 CTest、空の場所へ展開した候補のarm64と `codesign --verify --deep --strict` を確認した。同梱 `libreskia.dylib` は `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。実行と試験結果は `vertical-playback-list-native/`。Projectを別々に複製し、`--open`、`--ui-settings`、`--monitor-probe`、`--snapshot` を使用した。設定でStandardと縦表示機能を有効にし、両候補でAppKit窓・外枠とReskiaを有効にした。Core Audioの機器照会が応答しないため `no-hardware.dylib` を両候補に適用した。試行ごとの素材と設定のハッシュは `input.sha256` と `settings.sha256` にある。

## 通常表示、確定、保存

Treeから `00 Integrated Segment.sgp` を開き、横表示で無効な欄を確認した。StandardのVerticalで縦表示にし、一覧を開いてEscで欄に戻る。下矢印とReturnでPage Turnに確定すると縦Timelineにフォーカスが移り、診断値 `verticalPlaybackPages` は `true`。一覧を開き、先頭行の右端でKeyboard Followに戻すと `false` になった。英語1280 pt、日本語900 ptの2×と1×で両候補を照合した。旧候補のログは `Combo list items`、移行後は `Classic choice list` で、この操作列で従来一覧のログは0件だった。

英語と日本語の2×で、欄の `317,78,108,19` pt、一覧の `317,97,108,28` ptは一致した。英語の欄と一覧のKeyboard Followの文字幅は147物理px、日本語の鍵盤追従は70物理pxで一致。2行目の文字幅は各言語とも1物理px増え、輪郭は英語で最大1、日本語で最大2物理px上へ動いた。差があった画素は英語の欄878／8,208、一覧1,353／12,096、日本語の欄937／8,208、一覧1,534／12,096。英語・日本語の画像と座標は `vertical-playback-{old,native}*`、1×の画像と座標は `vertical-*-one-x-*`、輪郭の計測は `vertical-playback-pixels.txt` にある。倍率試験後はデスクトップを2×へ戻した。

英語2×でPage TurnのままSave Projectし、同じProjectと設定で別起動した。両候補で `verticalView="1"`、`verticalPages="1"` を含むTimelineの設定XMLが一致し、縦表示とPage Turnが復元された。保存・別起動の前後でProjectと参照文書は全バイト一致した。`vertical-pages-retry-{old,native}/` に設定・AX・照合結果を保存した。

## 診断PNGと復旧

新候補の通常表示と全窓診断PNGを日英・1×／2×で採取した。英語2×で一覧を初めて開くときに `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` を使い、AppKitの状態表示、再描画後の一覧、Esc、Page Turnのキー確定と欄の復帰を照合した。別の起動で欄と一覧の強制失敗を `resize` にし、開いた一覧のまま実機を2×→1×→2×へ切り替えた。最初の切替は欄と一覧、次の切替は開き直した一覧のサーフェスが前フレームを保持した。再描画後のPage TurnとKeyboard Followの確定、フォーカスと診断値を照合した。`vertical-playback-native-failure/`、`vertical-scale-failure-final/` に画像とログがある。

通常起動の実機再生で鍵盤追従とページ送りを再試験する。倍率の異なる物理ディスプレイ間の移動、再生中の表示、横・縦Timelineの性能条件は製品全体の試験に引き継ぐ。外部証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/` の各試行と `vertical-playback.zsh`、`vertical-playback-save.zsh`、`vertical-scale-failure.py`、`vertical-one-x.py`。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

同候補でTransportのPrimary、Default AudioPathの一覧を再試験した。直前の専用一覧と位置・画素が一致した。子文書を閉じてTreeを浮動化した主窓PNGも再試験し、Primary、Default AudioPath、Bookmarksの各欄は画面との最大チャンネル差1を保持した。`next-combo-status.txt` と `vertical-transport-regression-pixels.txt` に値を保存した。

## DLS試聴先の再開用比較

同じ候補で `S3 Study.pro`（`a7fc6e9acbd3e6b7436051fe76b83928824a9f9e78aae90a7732feb524ec50af`）と `S3 Collection.dlp`（`b43830ac490eeae3fa07346ead20012e33b83b4fa2e7d3f216ed3688d4fac105`）を使った。先行試行の設定（`fd347923def95fc671ac3156bb30b93bc1c6f4fc6a0e628d9fbc072c7d1c55ef`）で `DLS Conditions (Audition)` を表示し、英語1280 pt・2×で欄 `51,138,198,19` pt、一覧 `51,157,198,28` ptを採取した。`Fixture 44.1k` でEsc、上矢印とReturnでMac Software Synthesizerへ切り替えて編集・削除の無効、一覧右端から `Fixture 44.1k` へ戻して編集・削除の有効を確認した。試行前後の入力は全バイト一致。`dls-target-old/` と `dls-target-baseline.zsh` が再開用の証拠。[先行の試聴と実機出力](macos-reskia-bookmark-transport-integration-2026-11-29.md#dls試聴先)
