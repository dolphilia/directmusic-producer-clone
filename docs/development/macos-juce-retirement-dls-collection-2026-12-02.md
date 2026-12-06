# DLS Collectionの5編集ページの描画退役

2026-12-02（日本時間）。DLS CollectionのInstrument、Region、Sample / Loop、Envelope、PCM Editで、背景、ラベル、状態欄、操作ボタン、PCM波形と鍵盤範囲をReskiaへ移した。入力欄は子文書のpeer内のAppKitテキスト欄に移し、既存のコンボと同じ子文書で表示する。ページに応じて入力値とアクセシビリティ名を切り替える。Returnでの確定、Esc、PCMの選択と挿入位置、アプリのクリップボードと文書履歴は既存のDLSコマンドを通る。[Collectionの実装](../../apps/desktop/src/editors/DlsEditor.cpp) · [AppKit入力欄](../../apps/desktop/src/appearance/ClassicTextInput_mac.mm) · [既存の4コンボ](macos-juce-retirement-dls-collection-combos-2026-11-30.md)

## 候補と素材

署名済みZIPの新規展開済みarm64実行ファイルのSHA-256は `1febfb407b7f51785eed86a8ac6c3e5c3f9c11b857985a91872d565ad034cc4f`、ZIPは `8a30daf9bef75060d2c4e27f579383c8481c53f8a19cdd9ecf02f79e0e400104`。標準Release 160件と比較構成159件のCTestが通過した。先行候補は `6c6b699f…`。`S3 Study.pro` の `S3 Collection.dlp` にあるInstrument 1、Empty Instrument、Tone、Alternate 660と、独立した `Empty Collection.dlp` を使った。試行ごとに別の作業コピーを開いた。[候補とハッシュ](../../local/juce-retirement-dec01/dls-collection-candidate.JfPu9C/sha256) · [標準CTest](../../local/juce-retirement-dec01/dls-collection-candidate.JfPu9C/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/dls-collection-candidate.JfPu9C/compat-ctest.log) · [素材](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/materials.sha256)

受入証拠1,071ファイルと標準候補132ファイルをCT2000X8へ複製し、全ファイルのSHA-256と展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-dls-collection-2026-12-02.tsv)

## 画面と編集履歴

Instrument 1からEmpty Instrumentへ切り替えるとRegionの候補は既定値だけになる。Instrument 1へ戻り、Region 1（MIDI 60〜64）を選んでからAlternate 660へ切り替えると、Regionは既定値に戻った。英語1280 ptと日本語900 ptを各1×／2×で比較し、5ページのコンボ、入力値・位置、ボタンの有効状態で各16〜22項目が一致した。AppKitに移った入力欄のAXロールはテキスト欄になり、枠と文字の位置に画素差が出た。英語では比較範囲の波形とproperty pageのコンボが画素一致し、2×の鍵盤範囲は最大RGB 2階調の差だった。日本語900 ptではToneの波形の細線に画素差が出た。[英語2×のAXと画素](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/en2-compared.txt) · [英語1×のAXと画素](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/en1-compared.txt) · [日本語1×のAXと画素](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/ja1-compared.txt) · [日本語2×のAXと画素](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/ja2-compared.txt) · [操作の再現手順](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/collection.py)

Alternate 660のLoop lengthに仮入力してEscで0へ戻し、360フレームをReturnで確定した。文書のUndo後に保存したDLPは入力と全バイト一致し、Redoと別プロセスで長さ360を復元した。英語2×では波形をドラッグし、48 kHz・16 bit Monoのフレーム1,563から4,754の手前までを切り取った。挿入欄へ1,563を入力して貼り戻すと、保存DLPは切り取り前と全バイト一致した。独立RIFF検査で元の両波形、他のチャンク、Alternate 660のループ開始0・長さ360、切り取り後の残りのPCMを確認した。ループ保存と切り取り後のDLPは先行候補と全バイト一致した。[別起動の値](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/accepted-en2/restored.ax) · [切り取りの範囲](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/accepted-en2/selection.json) · [RIFF照合](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/final-riff.log)

標準バイナリでCollectionのReskia描画とAppKitの欄名設定を確認した。Collection用の比較構成のJUCE波形描画は標準バイナリから外れた。DLS Wave Poolは専用表示の確認へ引き継ぐ。[バイナリ照合](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/binary-routes.txt)

NameからProgramへTab、逆順にShift＋Tabで移った。診断PNGと同じ画面状態の比較では、波形・背景・鍵盤・選択した操作部品に最大RGB 1階調の差が出た。サーフェスの初回失敗時はAppKitの状態表示が出て、2×から1×への変更失敗時は直前のReskiaフレームが保持された。再描画後は両方向のTabと入力欄の復帰を確認した。[診断比較](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/diagnostic-compared.txt) · [初回失敗](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/edge-initial/runtime.log) · [倍率変更の失敗](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/edge-resize/runtime.log)

空のCollectionではInstrument／Waveの候補が空で、Escで欄へフォーカスが戻った。5ページを切り替えても編集入力欄は現れず、PCM EditではAudition、Trim、Scale、PCMクリップボードの4ボタンが無効だった。試験前後のファイルは全バイト一致した。[空CollectionのAX](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/edge-empty/empty-pcm.ax) · [先行候補との比較](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/empty-compared.txt)

InstrumentのDetailsでCollectionへ戻り、RegionのEditでWave Poolへ移ってからTreeでRegionを開き直した。Instrumentに戻って音名の確定・取消しと、EG1 Sustain 80.0%の履歴および保存を再確認した。[画面切替とInstrumentの回帰](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/instrument-regression/switches.log)

## 別起動と試聴

先行候補と新候補の両方で、ループを設定したAlternate 660をAuditionから試聴した。48 kHzのCore Audio callbackでDLSフレームを生成し、Stop後のピークは0だった。ルーティング欠落、外部callback欠落、レンダー期限超過はいずれも0件だった。保存済みProjectからtick 0〜3,072を出力した48 kHz・16 bitステレオの96,000フレームは、先行候補と全バイト一致した。WAVのSHA-256は `7a9c6c3c66517cd2a24e077373cb1495e37c65c7f8ad057aae1f7ccf6ba5b8cd` だった。物理出力の録音・聴取と物理ディスプレイ間の移動は最終統合試験へ引き継ぐ。[Core Audio比較](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/audio-compare.txt) · [範囲WAV](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/final-wav.log)

## 次の比較基準

`S3 Study.pro` のWavesからToneとAlternate 660を開き、DLS Wave Poolの波形と操作欄、スクロール、倍率、PCM範囲、ループ表示を照合する。独立 `Stereo.wvp` では、左右チャンネル、波形の編集、Wave Toolsと残る親画面、保存と別起動を照合する。2波形入りProject、48 kHz・16 bitステレオWaveと設定の作業コピーを用意した。[素材とハッシュ](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/materials.sha256) · [Wave Poolの横スクロールバー](macos-juce-retirement-dls-wave-scrollbar-2026-11-30.md) · [独立Waveの既存プロパティ](macos-juce-retirement-wave-property-page-2026-11-30.md)

## 2026-12-06の独立Collectionの波形と鍵盤

候補 `b6e9e6c7…` で独立Collectionの波形選択と鍵盤をAppKitへ移した。Alternate 660の英語2×では1,563〜4,753番、日本語1×では1,528〜4,714番のPCMを切り取り、貼り付けで元のサンプルと長さへ戻した。英語のPCM切り取りと貼り付け後の保存DLPは先行の受入候補と全バイト一致した。日英と共有方式でループ開始0・長さ360フレームを保存し、Undo／Redoと別起動で照合した。先行の独立候補を同じ手順で試した際は一度、Redo後に画面が360を示した時点の保存がUndo後の内容だった。比較には先行受入の保存データを用いた。[RIFF・保存・音声の照合](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-pointer-accepted.25bRzk/live/collection/pcm-riff-and-audio.log>) · [先行候補の試行](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-pointer-accepted.25bRzk/live/collection/final-prior-en2.driver.log>)

日英の独立Collectionで波形下の鍵盤とAuditionボタンから48 kHzのCore Audio callbackを確認した。Stop後のピークは0で、ルーティング欠落、外部callback欠落、レンダー期限超過は0件だった。[英語の鍵盤](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-pointer-accepted.25bRzk/live/collection/final-native-en2/keyboard-audio.json>) · [日本語の鍵盤](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-pointer-accepted.25bRzk/live/collection/final-native-ja1/keyboard-audio.json>)

## 2026-12-06の直接AppKit文書枠と単独DLP

候補 `be3a1d08…` で、Projectから開いた日英のCollection、単独DLP、Instrumentから切り替えたWave Poolに埋め込みpeerがないことを確認した。Collectionの4つの選択欄、無効なRegion一覧、波形範囲、切り取りと貼り付け、360フレームのループ、Undo／Redoと別起動を照合した。英語のProject・単独・共有方式では切り取り後の保存DLPも全バイト一致した。日英とも波形下の鍵盤とAuditionの48 kHz試聴を確認し、Stop後のピークは0だった。[独立RIFF照合と試聴](../../local/juce-retirement-dec01/appkit-direct-dls-ax-proof.ePi4zK/independent-dls-riff-audio.txt) · [単独DLPの別起動](../../local/juce-retirement-dec01/appkit-direct-dls-ax-proof.ePi4zK/collection/verified-standalone-en2/) · [Wave Poolの保存](../../local/juce-retirement-dec01/appkit-direct-dls-ax-proof.ePi4zK/pool/full-en2/)
