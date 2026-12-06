# 32グループとSignpost Trackの枠の描画退役

2026-12-02（日本時間）、段階2。共用 `TrackPropertiesPanel` の32個のTrack Groupチェックと枠、Signpost Trackの単一グループ用のラベルと説明、Audition SettingsのActivity Level枠を `GroupPagesForm` へ移した。標準構成のフォームはReskiaで描き、AppKitに提示する。チェックと既存の選択欄がアクセシビリティ、フォーカス、入力と編集コマンドを受け持つ。最後のグループの解除を拒否したときも、確定した値で描き直す。[フォームと接続](../../apps/desktop/src/editors/ProducerProperties.cpp) · [共用の枠とチェックの描画](../../apps/desktop/src/appearance/PropertyFrame.cpp)

## 候補と素材

先行候補は共用Flagsの移行後の `00c6a43a…`。候補ごとに独立したProjectの作業コピーを開いた。標準ReleaseのCTest 160件、比較構成159件が通過した。アドホック署名済みZIPを空の場所へ展開し、arm64と署名を確認した。共用の `PropertyFrame.cpp` のコンパイル依存にJUCEヘッダーは含まれない。[候補とハッシュ](../../local/juce-retirement-dec01/track-group-pages.7bqXgB/sha256) · [標準CTest](../../local/juce-retirement-dec01/track-group-pages.7bqXgB/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/track-group-pages.7bqXgB/compat-ctest.log) · [コンパイル依存](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/paint-deps.txt)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `2533d4527ca6d8b0e0d32862a1ce9780661c9a1ce44781a4ae230739f9a67b5f` |
| アドホック署名済みZIP | `6736dec173a9523d08261b98f4f3221f9ffe90dead3439ff2c600a4a92e19273` |
| 入力 `Project2.pro` | `3fcfdd9226ce236f195123494bfbdf347bd22043f04b85f4abac6a671bc1765d` |
| 入力 `Segment1.sgp` | `f465437cf706b216aed8eb227be6831bef694bc3906b6d69e3c326f76c07b896` |
| 入力 `S4 Integration.pro` | `9fbdf50b599b3c1fc1ae89fdd6bc462fbc787495766036e289cef99a181b642a` |
| 入力 `Embedded.sgp` | `c7357e51ef503ddf87a02d91e8b89cc9cc846910912abc4232116ac8e741d655` |
| 入力 `Timed Event Proof.pro` | `1f9fc20149560abb8563d9fcd02f5291c316c143789b0848ef8a901bafd281fa` |
| 入力 `Trigger Score.sgp` | `e2f2724e0698949d4d6176e31061df712c9fc744778624d07c014daefa2970f3` |

## Chordmap Trackの32グループ

`Project2.pro` の `Segment1.sgp` を開き、Chordmapトラックの名前側の見出しからF11を押した。「Track Group Assignment」でGroup 1だけがオン。TabとShift＋Tabで1、2、1の順に移動し、Spaceで最後の1件を解除しようとした後もGroup 1と入力のハッシュを維持した。Group 32を押している間はGroup 1だけが選択され、放すとGroup 1と32の両方がオンになった。Spaceで32を再度切り替えた。UndoはGroup 1だけ、Redoと別起動は両方を表示した。[再現手順](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/group-pages.py) · [英語の画面、AXと保存結果](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/native-chordmap-en/)

英語1×／2×で32個すべてのAX矩形、値、有効状態が一致した。2×では枠と32項目の106,288画素中6,580にRGB差があり、未選択のGroup 32のチェック枠は全画素一致した。選択済みのGroup 1の576画素中54に差があり、最大RGB差は17だった。保存した `Segment1.sgp` は先行候補と全バイト一致し、SHA-256は `4536a1dadb0c722ab8b1b231e15103216da57d7d9d55675a0cf6583673faa5de`。独立RIFF検査でオフセット2220の `trkh` マスクが `0x00000001` から `0x80000001` に変わり、差分はその最上位1バイトだった。[英語の画素比較](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/pixels-chordmap-en.txt) · [独立RIFF検査](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/verify-groups-riff.py)

英語2×で押下中のGroup 32のチェック枠は、先行候補と全画素一致した。Group 1にフォーカスして最後の解除を拒否した前後で、枠内の106,288画素が全画素一致した。[押下中の画素比較](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/pixels-chordmap-press-en.txt) · [複数選択の画素比較](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/pixels-chordmap-selected-en.txt) · [解除拒否前後の画素比較](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/pixels-chordmap-rejected.txt)

日本語1×／2×でも32個すべてのAX矩形、値、有効状態が一致した。2×の枠と32項目では106,288画素中7,866にRGB差があり、選択済みと未選択のチェック枠の差は英語と同じだった。最後の解除拒否、Group 32の選択、Tab、Space、Undo／Redo、保存と別起動を日本語で再試験した。日英の保存SGPは全バイト一致した。[日本語の画素比較](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/pixels-chordmap-ja.txt) · [日本語の診断PNG](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/native-chordmap-ja/diagnostic.png)

## Signpost Track

`S4 Integration.pro` の `Embedded.sgp` でSignpost Trackの見出しからF11を押した。「Track Group Assignment」のGroup 1と「Audition Settings」のBypass Activityをそれぞれ開き、Escで値を保持して欄へ戻った。下矢印とReturnでGroup 2、Homeと下矢印、ReturnでMedium Highを確定し、別起動で両方を復元した。英語2×の閉じた欄と独立パネルの一覧は全画素一致した。保存した `Embedded.sgp` のSHA-256は `f0c71bdce8cb7cf97ee2a7cae7b534aa1e82e798ae055df6a8dad80b314a7b0f` で、先行候補と全バイト一致した。独立RIFF検査で `trkh` のマスク1→2と `pspd` のActivity 4→1を確認し、他のRIFF内容が一致した。[画面・フォーカスと保存結果](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/native-signpost-en/) · [閉じた欄と一覧の画素比較](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/pixels-signpost-en.txt) · [独立RIFF検査の結果](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/independent-riff.txt)

## Script Trackの無効状態

`Trigger Score.sgp` のScript Trackの見出しから同じグループページを開いた。入力には32グループが設定され、両候補とも32個のチェックが無効だった。Group 32をクリックした前後で値、状態、Project一式のハッシュが一致した。英語2×でGroup 1と32のチェック枠の差は、それぞれ576画素中54で最大RGB差6だった。[無効の画面とAX](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/native-script-en/) · [無効状態の画素比較](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/pixels-script-en.txt)

## 診断とサーフェスの復旧

英語と日本語のChordmap、英語のSignpostグループ画面を `--snapshot-properties` で採取した。英語のChordmapで `PRODUCER_TRACK_GROUP_PAGES_SURFACE_FAILURE=initial` のAppKit状態表示と、`resize` の2×→1×→2×で前のReskiaフレームを保持したことをログで確認した。初回復旧後と倍率往復後の1×／2×の枠とチェックは通常時と全画素一致した。両試行で選択、最後の解除拒否、Undo／Redo、保存と別起動を行い、保存SGPは通常時と全バイト一致した。[英語Chordmapの診断PNG](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/native-chordmap-en/diagnostic.png) · [Signpostの診断PNG](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/native-signpost-en/diagnostic.png) · [復旧ログと画素比較](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/fault-groups-pixels.txt)

## 音声と保管

Signpost TrackでGroup 2とMedium Highを保存した `S4 Integration.pro` を別起動し、0〜6,144 tickを48 kHzのステレオ16-bit WAVに書き出した。192,000フレームのWAVは先行候補と全バイト一致し、SHA-256は `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。新候補の48 kHz Core Audio callbackで初回18,000フレームのDLS生成、再演奏、停止後2回のピーク0を確認した。音響録音・聴取と倍率の異なる物理ディスプレイ間の移動は統合試験へ引き継ぐ。[音声検証の手順](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/audio-groups.zsh) · [WAVの照合結果](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/audio.log) · [Core Audioの結果](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/audio/native/core.json)

署名済み候補、再現素材、画像、保存SGP、WAVと実機再生ログをCT2000X8に保管した。コピー先の署名、保存値、全ファイルのSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-track-group-pages-2026-12-02.tsv)

同じ候補と `Project2.pro` の作業コピーでChordトラックの見出しからF11を押し、次に移行する「Key」を開いた。Key RootがDb、Key Signatureが1、Flatsが選択され、4個のスピンボタンが有効だった。操作前後のProject一式のハッシュは一致した。[Keyの比較基準](../../local/juce-retirement-dec01/track-group-pages-proof.v4EQX5/next-chord-key-baseline/)
