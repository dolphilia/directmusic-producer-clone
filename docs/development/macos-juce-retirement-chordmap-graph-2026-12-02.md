# ChordMapのグラフ、Palette、ルーラーの描画退役

2026-12-02（日本時間）。Chord Path and SignpostsとMap Detailsで共用するグラフを専用Reskia面へ移した。節点、接続口、接続線、選択、ドラッグ中の線と矩形、挿入位置線を既存の編集座標で描く。グラフのスクロール範囲に合わせて表示領域分のバッファを確保する。Paletteの行、ルーラー、Paletteのドラッグ像もReskiaが描き、AppKitが提示する。既存のホストがキーボード、マウスとAXを仲介する。従来のグラフとルーラーの描画は互換構成に残る。[実装](../../apps/desktop/src/editors/ChordMapEditor.cpp) · [標準と互換のシンボル](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/binary-routes.txt)

## 候補と固定素材

比較基準のarm64は `0701f5c228ce7ee86597bc29440c96033d4bfae731ed964c79671faeb29fc3e4`。受入候補は `025689af0ee853fb56ae2be5a1d7944a0143411de795872aa318eccfd536f933`、ZIPは `19274929f5a11fd8da3f9824db0b70226bcfeec6ca9fdd0ebb2b05b8c72e567e`。外部作業ディスク上で標準と互換をビルドし、標準160件、互換159件のCTestが通過した。別ディレクトリに展開したアドホック署名と固定Reskiaのハッシュを照合した。[ハッシュ](../../local/juce-retirement-dec01/chordmap-graph-candidate.NABTev/sha256) · [標準CTest](../../local/juce-retirement-dec01/chordmap-graph-candidate.NABTev/release-ctest.log) · [互換CTest](../../local/juce-retirement-dec01/chordmap-graph-candidate.NABTev/compat-ctest.log)

`Path Study.pro` のTreeで `EditMap.cdp` を展開し、子文書 `EditMap` を開いた。素材は試行ごとに複製した。[入力のハッシュ](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/materials.sha256) · [通常の操作手順](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/acceptance.py)

## グラフの編集と保存

3種類の保存CDPは先行候補と全バイト一致した。選択矩形とPaletteの配置はEscで取り消せた。3種類ともUndoで入力のCDPに戻り、Redoで変更後のCDPを再現した。節点の位置は別起動した文書のAX座標にも反映された。[独立RIFFの照合](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/riff.json) · [別起動時の座標](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/reopen-edit-en2/initial-position.json)

| 操作 | 独立RIFFで確認した値 |
| --- | --- |
| `2DM` の節点を左28、下18 ptへ移動 | 節点2の `mcxy` が `(120, 75)` から `(92, 93)` へ変化。 |
| `1BM` の既存接続口を `2EM` へドラッグ | `ncsq` の行先だけが節点2から3へ変化。 |
| Paletteの `A# M` をグラフへドラッグ | 節点5を追加し、`mcxy` に `(240, 258)` を保存。 |

## 画面・スクロール・復旧

英語1280 pt・2×で、通常、Paletteと接続の選択、矩形選択、節点のドラッグ中と保存後、Map DetailsのAXと画素を比較した。グラフ・Palette・ルーラーの位置、節点と接続口のAX、スクロールの範囲と位置が一致した。文字、線の端、グラデーションには画素差がある。横637／縦82 ptまでのスクロール、900 ptへの縮小、Map Detailsからの復帰後の横36／縦0 ptを照合した。[AXと画素の比較](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/final-edit-pixels.txt) · [スクロール位置](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/final-path-en2/path-positions.txt)

標準候補の診断PNGを同じ初期表示の実画面と比較した。最大のRGB差はグラフで3階調、Paletteとルーラーで各1階調だった。[診断PNGの画素比較](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/accepted-diagnostic-pixels.txt)

英語1280 ptの1×と日本語900 ptの1×／2×でも、初期表示、Paletteと接続の選択、Map Detailsへ切り替えた状態のAXを照合した。英語1×と2×ではChord Pathへ戻る操作も照合した。[英語1×](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/accepted-en1-pixels.txt) · [日本語1×](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/accepted-ja1-pixels.txt) · [日本語2×](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/accepted-ja2-pixels.txt)

グラフ、Palette、ルーラーの初回作成失敗でAppKitの状態を出し、倍率変更の失敗では直前のフレームを保持した。1×から2×へ戻したあともPaletteと接続を選択できた。Paletteのドラッグ像にも初回作成失敗を送り、ドロップ後のCDPが通常試行と一致した。[強制失敗ログ](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/fault-surfaces.txt) · [倍率復帰後](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/fault-resize/recovered-2.png)

## 音声の回帰

既存の生成済み `PathProbe.sgp` とDLSを含む `Path Study.pro` に、節点移動後のCDPを置いて別プロセスで起動した。0〜18,432 tickの48 kHz・16 bitステレオWAVは576,000フレームで、先行候補、受入候補、直前の接続検証の範囲WAVと全バイト一致した。短い再生プローブでは48 kHzのCore Audio callbackでDLSの発音とStopを確認し、2回のStop後のピークは0だった。音響録音・聴取と物理ディスプレイ間の倍率変更は最終統合試験へ引き継ぐ。[WAVの照合](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/audio-final/report.json) · [実機のCore Audio](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/audio-final/final/core-audio.json)

受入証拠883ファイルと標準候補132ファイルをCT2000X8へ複製し、全ファイルのSHA-256と展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-chordmap-graph-2026-12-02.tsv)

## 次の比較基準

同じ `Path Study.pro` でSignpost表の行、セル、空行とグループ選択を照合する。Map Detailsのフォーム、ラベル、操作部と文書背景も残る。開始・終端Signpostの作成、Cadenceとグループ、範囲WAVの先行手順を再利用する。グラフのコンテキストメニューは共用ポップアップの退役項目に引き継ぐ。[Signpostと和声の先行試験](macos-reskia-band-chord-map-2026-11-29.md) · [接続・生成の受入](macos-juce-retirement-chord-connection-2026-12-02.md)

## 2026-12-06の独立ChordMap Palette

独立ウィンドウのPaletteをAppKitの一覧へ接続した。既存の行選択、Pathと連動するスクロール、Reskiaのドラッグ像を使い、ドラッグ開始位置を表示中の行に合わせた。英語2×と日本語1×でA# Mをドラッグし、Escで取消し、確定後のUndo／Redoを照合した。幅900 ptの日本語では、可視のChord Path内にドロップ先を置いた。[英語の操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-dls-chord-palette-accepted.9SzUPF/palette/native-en2/>) · [日本語の操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-dls-chord-palette-accepted.9SzUPF/palette/native-ja1-inbounds/>)

英語の独立・共有・先行候補の保存CDPは全バイト一致した。独立RIFF検査ではA# Mの節点5だけが座標 `(240, 258)` に加わった。日本語の狭い窓では `(216, 258)` に保存した。英語5状態のルーラー・グラフ・Paletteは全画素一致した。見切れた最下行のAX高は表示範囲の16 ptで、旧欄の33 ptから絞られた。[英語RIFF](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-dls-chord-palette-accepted.9SzUPF/palette/pcm-independent-riff.log>) · [画素とAX](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-dls-chord-palette-accepted.9SzUPF/palette/pixels-en2.log>) · [日本語RIFF](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-dls-chord-palette-accepted.9SzUPF/palette/japanese-riff-and-audio.log>)

保存CDPを含むProjectの再起動で48 kHzのCore Audio callbackがDLSを生成し、2回のStop後のピークは0だった。0〜18,432 tickの48 kHz・16 bitステレオ576,000フレームの範囲WAVは先行候補と全バイト一致した。候補 `be3a1d08…` の標準160件、比較159件のCTest、展開後の署名と監査用コードを確認した。候補268ファイル、DLS 891ファイル、Palette297ファイルを照合してCT2000X8へ保管した。[音声と範囲WAV](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-dls-chord-palette-accepted.9SzUPF/palette/audio-final/report.json>) · [候補と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-dls-chord-palette-accepted.9SzUPF/package/>) · [保管台帳](../../local/external-storage/juce-retirement-direct-dls-chord-palette-2026-12-06.tsv)

## 2026-12-06の独立ChordMapグラフ背景

独立Chord Pathの背景をAppKitのポインターとキー入力へ接続した。英語2×・日本語1×で右クリック、Insert、全選択からのDelete、Undoと保存を試験した。独立RIFF検査で節点1〜4から節点5が追加されること、全選択後のDeleteで節点0件になること、Undo保存が入力と全バイト一致することを確認した。[日英の独立RIFF検査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-graph-input-accepted.Mo3Uou/live/background-riff.log>) · [英語の操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-graph-input-accepted.Mo3Uou/live/native-bg-en2/>) · [日本語の操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-graph-input-accepted.Mo3Uou/live/native-bg-ja1/>)

矩形選択のEsc、節点移動、接続変更、Paletteドラッグ、Undo／Redoを確認した。節点2を `(92, 93)` へ移したCDPは先行・独立・共有方式で全バイト一致した。節点移動中・確定後と矩形選択のルーラー、グラフ、Paletteは比較領域で全画素一致した。macOSメニューバーのAX操作は独立・共有ともにエラーを返したため、表示されたウィンドウ内のChordmapメニューをクリックし、Map DetailsとChord Pathの往復を照合した。[画素とAX](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-graph-input-accepted.Mo3Uou/live/pixels-en2.log>) · [独立方式のDetails往復](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-graph-input-accepted.Mo3Uou/live/native-edit-visible-en2/>) · [共有方式のDetails往復](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-graph-input-accepted.Mo3Uou/live/shared-edit-visible-en2/>)

署名済み候補 `cb3c1096…` の標準160件、比較159件のCTest、展開後の署名と監査用コードを照合した。範囲WAVは先行と全バイト一致し、48 kHzのCore AudioでDLS再演奏と2回のStop後のピーク0を確認した。候補268ファイルと検証資料473ファイルを照合してCT2000X8へ保管した。[音声](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-graph-input-accepted.Mo3Uou/live/audio-final/report.json>) · [候補と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-graph-input-accepted.Mo3Uou/package/>) · [保管台帳](../../local/external-storage/juce-retirement-native-chordmap-graph-input-2026-12-06.tsv)

## 2026-12-06の独立ChordMap節点と接続口

独立Chord Pathの節点と接続口をAppKit入力へ接続した。英語2×・日本語1×の節点移動と英語の接続変更で、ドラッグ中の座標とEscでの復元、確定・保存・Undo／Redoを確認した。節点のAX矩形は見えている幅60 ptの本体に合わせ、接続口は別の9 ptの操作領域として提示した。節点2の移動と既存接続口の変更は先行候補と同じCDPになり、節点移動は日英と共有方式で一致した。Paletteの配置と背景操作も再試験した。[節点の取消し](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-node-port-accepted.2iX286/live/node-en2/>) · [日本語](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-node-port-accepted.2iX286/live/node-ja1/>) · [接続変更](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-node-port-accepted.2iX286/live/port-en2/>) · [保存比較](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-node-port-accepted.2iX286/live/saved-sha256.log>)

同じ操作列で採取した英語2×の通常表示、矩形、ドラッグ中とRedo後は、ルーラー、グラフ、Paletteの比較領域で全画素一致した。取消し後に保存を挟んだ別の試行では、ドラッグ中の1BMの選択色に差があった。確定後の画素と保存CDPは一致した。[同じ操作列の画素](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-node-port-accepted.2iX286/live/equal-actions-pixels-en2.log>) · [取消しを含む操作列の画素](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-node-port-accepted.2iX286/live/pixels-en2.log>)

署名済み候補 `54195b1c…` では標準160件、比較159件のCTestが通過し、展開後の署名と監査用コードを照合した。範囲WAVは先行と全バイト一致し、48 kHzのCore Audioで再演奏とStop後のピーク0を確認した。候補268ファイルと検証資料412ファイルを照合してCT2000X8へ保管した。[範囲WAVと再演奏](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-node-port-accepted.2iX286/live/audio-final/report.json>) · [候補と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-chordmap-node-port-accepted.2iX286/package/>) · [保管台帳](../../local/external-storage/juce-retirement-native-chordmap-node-port-2026-12-06.tsv)

## 2026-12-06の独立ChordMapスクロールバー

Chord Path下端、グラフの両軸、Detailsフォームの縦レールをAppKitへ接続した。Chord Path下端はPaletteを含む幅で描き、ページ送りとつまみの位置はグラフの可視範囲から求める。日英で矢印・ページ送り・つまみ・フォーカス後のキーを確認した。英語2×の横は0→24→303→539 pt、縦は0→33→91 ptと進み、フォーカス中の上矢印で58 ptに戻った。日本語1×と共有方式でも座標とProjectの全バイト保持を確認した。初回描画失敗後に矢印、ページ送りとドラッグを再試験した。[英語](../../local/juce-retirement-dec01/appkit-native-chordmap-rails-proof.wue0j1/native-en2/positions.json) · [日本語](../../local/juce-retirement-dec01/appkit-native-chordmap-rails-proof.wue0j1/native-ja1/positions.json) · [共有](../../local/juce-retirement-dec01/appkit-native-chordmap-rails-proof.wue0j1/shared-en2/positions.json) · [初回復旧](../../local/juce-retirement-dec01/appkit-native-chordmap-rails-proof.wue0j1/native-fault-en2/)

Detailsのグラフが表示範囲に収まる通常素材と、節点4を試験コピーの `mcxy` で `(216, 138)` から `(960, 650)` に置いた素材を比較した。後者ではDetailsの横539→563→539、縦91→124→91とPathへ戻った位置が先行と一致した。760 ptのSignposts Detailsのフォームは、矢印で0→16→0、ホイールで73 ptまで進み、Levels欄が表示された。先行候補とレールのAX矩形・値が一致し、初期、矢印、DetailsとPath復帰後の画素は一致した。ページ送りやつまみを動かした一部状態では画素差を記録した。[Detailsの両軸](../../local/juce-retirement-dec01/appkit-native-chordmap-rails-proof.wue0j1/native-extents-en2/positions.json) · [フォーム](../../local/juce-retirement-dec01/appkit-native-chordmap-rails-proof.wue0j1/candidate-form-en2/form-positions.json) · [画素詳細](../../local/juce-retirement-dec01/appkit-native-chordmap-rails-proof.wue0j1/rail-pixel-comparison.txt)

署名・展開済みarm64実行ファイルは `bae937256ece49893246656c4940af2c7704021f66027c844959233125acf252`、ZIPは `bdf68f7616fe4218c82637c504a3e9c8d2e849c27d3bd4656f7beab6f5b56b84`。標準160件と比較159件のCTestが通過した。描画専用143オブジェクトのJUCEヘッダー参照と、リンクしたアプリ側74オブジェクトの旧描画への直接参照は各0件だった。リンク入力は `juce_graphics` 18件、`juce_gui_basics` 5件。範囲WAVは先行と同じ `76e9c7864dae53058b391edc8d692e9aa80a9ce322539976187b3c07524f055f` で、48 kHzのCore Audio callbackでDLS再演奏とStop後のピーク0を確認した。CT2000X8で候補268ファイルと検証資料504ファイルのハッシュ、展開署名を照合した。[音声](../../local/juce-retirement-dec01/appkit-native-chordmap-rails-proof.wue0j1/audio-final/report.json) · [標準・比較と監査](../../local/juce-retirement-dec01/appkit-native-chordmap-rails-signed.zK9fUV/) · [保管台帳](../../local/external-storage/juce-retirement-native-chordmap-rails-2026-12-06.tsv)

## 2026-12-06の独立ChordMapの仕切り

Chord PathとSignpost表の境界のドラッグ・キー・AXをAppKitへ移した。編集中の窓幅と左ペインの最小寸法から設定可能な幅を計算し、Map Detailsを表示中はPathの仕切りを閉じる。英語2×と日本語1×で30 ptの幅変更、ドラッグ中の表示、Escでの復元、確定後の矢印キーによる8 ptの移動、AX指定での復元を確認した。英語でDetailsへ移るとAXから消え、Pathに戻ると元の幅で表示された。共有方式でドラッグを再試験し、全試行で入力Projectを全バイト保持した。先行候補と比較した通常・ドラッグ中・確定後で、仕切りの15,736画素と両側の62,800画素はそれぞれ一致した。[英語](../../local/juce-retirement-dec01/appkit-native-chordmap-divider-proof.pSAM4E/native-en2/divider-result.json) · [日本語](../../local/juce-retirement-dec01/appkit-native-chordmap-divider-proof.pSAM4E/native-ja1/divider-result.json) · [画素](../../local/juce-retirement-dec01/appkit-native-chordmap-divider-proof.pSAM4E/divider-pixels.log)

同じAppKit部品を使うAudioPathとToolGraphで、ドラッグ、Esc、確定とProjectの保持を再試験した。署名・展開済みarm64実行ファイルは `a1030fa751beae522cc920a9f92bceff01c91d457b904752d905c21737af2a85`、ZIPは `d387e472c15921733def3234d40a06ef69b0c16d5d9a46e26f1e7fe2bed9c66e`。標準160件と比較159件のCTestが通過した。描画専用143オブジェクトのJUCEヘッダー参照、リンクしたアプリ側74オブジェクトの旧描画への直接参照は各0件。リンク入力には `juce_graphics` 18件と `juce_gui_basics` 5件が残る。CT2000X8で候補268ファイルと試験資料271ファイルのハッシュ、展開署名を照合した。[AudioPath](../../local/juce-retirement-dec01/appkit-native-chordmap-divider-proof.pSAM4E/audiopath-regression-en-audiopath/divider/) · [ToolGraph](../../local/juce-retirement-dec01/appkit-native-chordmap-divider-proof.pSAM4E/toolgraph-regression-en-toolgraph/divider/) · [候補と監査](../../local/juce-retirement-dec01/appkit-native-chordmap-divider-signed.qZ930I/) · [保管台帳](../../local/external-storage/juce-retirement-native-chordmap-divider-2026-12-06.tsv)

## 2026-12-06のChordMap文書の直接AppKit表示

ChordMapの独立文書をAppKit文書枠へ直接載せ、埋め込みpeerを外した。Chord Pathの背景・節点・接続口、Palette、Signpostの入力に加えて、Map Detailsの節点の移動と取消し、フォームと和声鍵盤を同じ枠へ接続した。親ビューのホイールはポインター位置からフォームとグラフの対象を選ぶ。英語のProjectと単独CDP、日本語のProject、保存後の別起動の監視出力は `activeDocumentHasPeer: false` だった。共有方式のDetails、同じ親ビューを使うBandとDLS Instrumentの短いビューポートも操作した。[埋め込みpeerと保存CDP](../../local/juce-retirement-dec01/appkit-direct-chordmap-key-hover-proof.lAbXDO/direct-cdp-and-peer.log) · [Band](../../local/juce-retirement-dec01/appkit-direct-chordmap-key-hover-proof.lAbXDO/Band/outer-scroll/) · [DLS](../../local/juce-retirement-dec01/appkit-direct-chordmap-key-hover-proof.lAbXDO/DLS/viewport/)

背景の右クリック、Insert、全選択、DeleteとUndo、Detailsの節点移動、Pathの接続変更とPaletteドラッグのEsc・確定、SignpostからのCadenceの追加を試験した。Detailsの移動後CDPと、接続、Palette、Cadenceの4状態は比較した保存CDPと全バイト一致した。狭いDetailsフォームでは矢印とホイールでスクロールし、末尾のLevels欄を確認した。[節点](../../local/juce-retirement-dec01/appkit-direct-chordmap-key-hover-proof.lAbXDO/details-node-en2/) · [単独CDP](../../local/juce-retirement-dec01/appkit-direct-chordmap-key-hover-proof.lAbXDO/direct-standalone-en2/) · [フォーム](../../local/juce-retirement-dec01/appkit-direct-chordmap-key-hover-proof.lAbXDO/direct-form-en2/form-positions.json)

和声鍵盤では白鍵、矢印とSpaceによる黒鍵、Tabで移ったスケール鍵盤、履歴と別起動を照合した。先行のAppKit試行では黒鍵の下の白鍵にホバー色が付き、白鍵の936画素に最大22階調の差が出た。前面の鍵だけを強調する修正後、同じ操作列の5状態で60鍵のAXと、和音側37,696画素・スケール側12,920画素がそれぞれ一致した。保存結果は日英と先行で一致した。初回復旧と浮動Chord Propertiesは先行試行でも照合した。[和声鍵盤の画素・AX・CDP](../../local/juce-retirement-dec01/appkit-direct-chordmap-key-hover-proof.lAbXDO/harmony-comparison.log) · [日本語の保存](../../local/juce-retirement-dec01/appkit-direct-chordmap-key-hover-proof.lAbXDO/native-ja1/) · [先行試行の保管台帳](../../local/external-storage/juce-retirement-native-chordmap-harmony-first-hover-trial-2026-12-06.tsv)

署名・展開済みarm64実行ファイルは `3c2ad2bed1af11cd13eea4b48806cb4f69c4a0b97ed6eb08896a9e067a7eb612`、ZIPは `1b28028263ed98c1d38218808b85c3cf267ac973baa775ad0a45d4d710f2d0b9`。標準160件と比較159件のCTestが通過した。リンクコードを展開実行ファイルと照合し、描画専用143オブジェクトのJUCEヘッダー参照とリンクしたアプリ側74オブジェクトの旧描画への直接参照は各0件だった。製品のリンクには `juce_graphics` 18入力、`juce_gui_basics` 5入力が残る。48 kHzのCore Audio callbackでDLSの再演奏とStop後のピーク0を確認し、576,000フレームの範囲WAVは先行と全バイト一致した。CT2000X8で候補268ファイルと検証資料613ファイルのハッシュ、展開署名を照合した。[音声](../../local/juce-retirement-dec01/appkit-direct-chordmap-key-hover-proof.lAbXDO/audio-final/report.json) · [候補と監査](../../local/juce-retirement-dec01/appkit-direct-chordmap-key-hover-signed.rMwh4v/) · [保管台帳](../../local/external-storage/juce-retirement-direct-chordmap-2026-12-06.tsv)
