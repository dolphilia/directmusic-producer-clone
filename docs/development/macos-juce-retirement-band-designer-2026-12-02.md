# Band Designerの表・ミキサー・DLSキー範囲と親画面の描画退役

2026-12-02（日本時間）。Band DesignerのPChannel行と6列、選択とフォーカスの点線、ミキサーの格子とマーカー、DLSキー範囲、親画面の背景・案内・ボタンをReskiaとAppKitへ移した。表内と親画面のスクロールバーは共用Reskia部品を使用する。表見出しの描画、入力座標、列幅の変更、PChannel選択、ドラッグによる編集とAXは既存経路に接続した。親画面はスクロール中に各描画面の表示範囲を切り取る。[Band Designer](../../apps/desktop/src/editors/BandEditor.cpp) · [診断PNGの経路](../../apps/desktop/src/Main.cpp)

## 候補と素材

署名済みZIPから新規展開したarm64実行ファイルのSHA-256は `dbac8d553dbc18608ee7f0a52e6679a8b6d38c38151df52dcdb1ff5cc5ceb6e9`、ZIPは `6fef330981fb4aeee58f23d655be343e721e0a32ad6fa6f7211b8b937d899246`。標準ReleaseのCTest 160件と比較構成159件が通過した。画面・保存値・音声の比較には `b955a4a3…` を使用した。[候補とハッシュ](../../local/juce-retirement-dec01/band-designer-candidate.0UmdvU/sha256) · [標準CTest](../../local/juce-retirement-dec01/band-designer-candidate.0UmdvU/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/band-designer-candidate.0UmdvU/compat-ctest.log) · [比較候補](macos-juce-retirement-script-rows-2026-12-02.md)

受入証拠1,117ファイルと標準候補132ファイルをCT2000X8へ複製し、全ファイルのSHA-256と展開アプリのコード署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-band-designer-2026-12-02.tsv)

独立Bandは `BandProject.pro` と `Standalone Band.bnp`、埋め込みBandは `Band Study.pro` と `Segment1.sgp` の作業コピーを使用した。出自と4ファイルの値を先行の表見出し試験に照合した。独立の表には16 PChannelがあり、先頭行にSynVoxがある。埋め込みBand0のPChannel 2は無効、PChannel 10はRoomを割り当て済み。[素材のハッシュ](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/materials.sha256) · [先行試験の素材](macos-juce-retirement-document-table-headings-2026-11-30.md#候補と素材)

## 表・ミキサー・鍵盤の比較

英語1280 ptと日本語900 ptの1×／2×で、表と操作部品のAX位置、PChannelの無効・選択、ミキサーのドラッグ中の位置とPan／Volume表示、DLSキーの選択を照合した。独立BandでPCh#の境界を19 ptドラッグし、16行目がスクロールでy492から447 ptに移動し、戻ることを確認した。埋め込みBandは親Segmentと左右に整列し、子窓をスクロールしてDLSキーを表示した。狭幅のAssign DLSは参照先の候補がなくOKが無効だった。Escで閉じ、親Segmentへ復帰した。空のBandでは表に行がなく、Assign DLSとキー範囲ボタンは無効だった。[英語のAXと画素](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/final-en-pixels.log) · [日本語の狭幅](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/final-embedded-pixels.log) · [DLSなしの選択画面](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/narrow-final/dls-dialog.ax) · [空のBand](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/empty-final/band-2x.png)

比較したミキサーの格子領域は画素一致した。初回候補 `d45d6eba…` では鍵盤の小数位置の縁に最大RGB 106階調の差があった。Reskiaの塗りで小数位置の縁をアンチエイリアスする設定に揃え、最終候補では比較した鍵盤領域の差は最大2階調になった。診断PNGは日英で行、ミキサー、操作ボタンを、英語では鍵盤も比較した。同じ表示状態の画面との差は最大1階調だった。[初回の画素差](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/english-pixels-ax.txt) · [最終候補の診断PNG比較](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/diagnostic-comparison.txt)

表、ミキサー、鍵盤、親画面の4面でサーフェスの初回作成と2×から1×への変更を失敗させた。初回のAppKit状態表示と倍率変更時の直前フレーム保持の後、同じ編集と保存を実行した。標準実行ファイルに直接描画の4シンボルがあり、対応する旧描画名6件はなかった。[初回失敗](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/final-initial/runtime.log) · [倍率変更の失敗](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/final-resize/runtime.log) · [バイナリの照合](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/standard-band-routes.txt)

## 編集、保存と別起動

PChannel追加の取消し後に、ミキサーを右へ24 pt、上へ12 ptドラッグした。No Keys、All Keys、Undoを経て、鍵盤でMIDI 60〜72を指定し、Undoでミキサー編集直後へ、Redoでキー範囲の設定後へ戻した。保存したBNP・SGPは先行候補と全バイト一致した。独立RIFF検査では、独立BandのPChannel 1でPan 64→75とVolume 100→107、埋め込みBandのPChannel 10でPan 64→75とVolume 64→71、両方でキー範囲60〜72と対応フラグの変更を確認した。ほかのPChannelとRIFFの内容は維持した。[保存RIFF](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/final-riff.log)

保存BNPのSHA-256は `da27aabefb681f169446d97ff4c93a77ed460d5a1d2e580fb8c2e2ec0f389caa`、SGPは `16400447344c0761d190ac820db9ab7db65930dc249293097308f8f98f160c9b`。別起動でPan／Volumeとキー範囲を復元した。親Segmentのtick 0〜6,144を書き出した48 kHz・16 bitステレオWAVは192,000フレームで、先行候補と全バイト一致した。SHA-256は `0e446de85774a0b91b7f570558d106a29c7be444c6c499770fcb4445b7fe2486`。[独立Bandの別起動](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/reopen-final-en.log) · [固定範囲WAV](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/export-final.log)

保存した親Segmentを先行・最終候補の別起動で再演奏し、48 kHzのCore Audio callbackで非ゼロ出力と即時停止後のピーク0を確認した。最終候補で再度先頭から再生すると、tick 61,440、40秒で自然終了した。ルーティングの欠落、外部callback欠落とレンダー期限超過は0件だった。演奏は内蔵音源で、DLS発音フレームは0だった。スピーカー出力の録音・聴取と物理画面間の移動は最終統合試験に引き継ぐ。[先行候補のCore Audio](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/play-prior/playback.json) · [最終候補のCore Audio](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/play-final/playback.json)

## 次の比較基準

`S3 Study.pro` の `S3 Collection.dlp` からInstrument 1のC5〜E5 Regionを開き、Instrumentパネルの枠、背景、ラベル、入力・操作部品と親ビューポートを移す。すでに移した鍵盤・Region・エンベロープ、Region Waveとの重なりや位置、狭幅でのスクロールとEG1編集・試聴を比較する。比較用のProject・DLP・設定を作業ディスクに複製し、先行記録のSHA-256を照合した。Bandの右クリックメニューとツールチップは共用UIの退役工程に引き継ぐ。[DLSの先行候補と手順](macos-juce-retirement-dls-instrument-2026-11-30.md) · [作業コピーのハッシュ](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/materials.sha256)
