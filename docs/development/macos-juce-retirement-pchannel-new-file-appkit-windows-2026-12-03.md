# PChannel一覧と新規ファイルのAppKit窓

標準のPChannel一覧とCreate New File(s)からJUCE peerを外した。AppKitの独立窓、入力とアクセシビリティを、Reskiaのフォームと共用一覧へ接続した。ToolGraph・Mute・Bandの候補番号と割当済みチャンネルの判定を比較構成と共有する。新規ファイルは従来の文書作成、既定名とフォルダの規則を呼ぶ。[PChannel](../../apps/desktop/src/editors/PChannelListWindow_mac.mm) · [割当の共用処理](../../apps/desktop/src/editors/PChannelListValues.h) · [新規ファイル](../../apps/desktop/src/editors/NewFileWindow_mac.mm)

署名済みarm64展開実行ファイルは `947f7885c307f6503049724e81f40f829bfae6eba132ee0a67c55f87638396cf`、ZIPは `9d904706c71e57741b5f4771f112ff029b5810cc64f61430492eb852101b87b4`。標準ReleaseのCTest 160件と比較構成159件が通過した。[候補・署名とCTest](../../local/juce-retirement-dec01/appkit-modal-single-dispatch-signed.5Dr1VI/)

## PChannel一覧

ToolGraphの英語2×では占有済みの1、上限超過の入力、入力とスピン、Tab、単独追加と削除、Add Next 16を確認した。ShiftとCommandで2・3・5を選んで削除し、4を含む残りの行とCommand＋Aからの一括削除を照合した。Muteは英語2×のセルと折りたたんだ見出しから開いた。見出しではRemapが無効、Add/Removeは有効だった。Bandの日本語2×、Mute、ToolGraphで取消し、確定、Undo／Redo、保存、別起動を確認した。編集ファイルは先行とバイト一致した。[ToolGraph](../../local/juce-retirement-dec01/pchannel-appkit-single-toolgraph/) · [範囲・個別・全選択](../../local/juce-retirement-dec01/pchannel-appkit-single-multiple/) · [Mute](../../local/juce-retirement-dec01/pchannel-appkit-single-mute/) · [Mute見出し](../../local/juce-retirement-dec01/pchannel-appkit-single-mute-header/) · [Band](../../local/juce-retirement-dec01/pchannel-appkit-single-band-b/)

同じ展開候補でToolGraph、Mute、Bandを別プロセスで開き、保存・Undo・RedoのTGP／SGP／BNPを先行と比較した。範囲WAVは48 kHzのステレオで、それぞれ96,000、360,000、192,000フレームが先行と全バイト一致した。各素材で48 kHz Core Audioコールバックの発音、Stopと再演奏を取り、2回のStop後のピークは0だった。[保存と音声の独立照合](../../local/juce-retirement-dec01/pchannel-appkit-single-audio/summary.json)

## 新規ファイル

英語2×のCommand＋Nで11種類、Treeのフォルダから10種類を確認した。日英の試行で、既定名使用時と解除直後の無効状態、TabとShift＋Tab、Esc後のプロジェクトの維持、入力名がNew Projectシートへ渡ること、Scriptの任意名作成とBand・Chordmapの複数作成・保存・別起動を照合した。日本語1×では初回の描画障害とKotoeriの変換を確認した。変換中はOKが無効で、確定後に有効になった。英語2×の診断PNGと、同じ画面で2×→1×→2×に切り替えたときの旧フレーム保持・復旧を採った。[英語・診断と保存](../../local/juce-retirement-dec01/new-file-appkit-sheet-en2/) · [日本語・IMEと初回復旧](../../local/juce-retirement-dec01/new-file-appkit-sheet-ja1/) · [倍率変更](../../local/juce-retirement-dec01/new-file-appkit-sheet-resize-en2/) · [フォルダ](../../local/juce-retirement-dec01/new-file-appkit-sheet-folder-en2/)

独立RIFF検査で新規のScript・Band・ChordmapとProjectの参照を確認した。英語2×、日本語1×、倍率変更後の3組は生成GUIDとProject側の生成値・FILETIMEを揃えると先行候補と全バイト一致した。同じ試行で保存ファイルは別起動後も全バイト一致した。[保存の独立照合](../../local/juce-retirement-dec01/appkit-modal-and-new-file-proof.dfEDoM9V/new-file-save-verification.json)

英語2×の診断PNGとスクリーンショットでは、選択行の単色背景がどちらも8,193画素だった。スクリーンショットの生のRGB値には表示の色変換が入る。ToolGraphの2行を選んだ画面では選択背景を10,353画素確認した。[色と画素数](../../local/juce-retirement-dec01/appkit-modal-and-new-file-proof.dfEDoM9V/visual-counts.txt)

## 共用モーダルの入力と倍率

AppKitのモーダルセッションを開始したあと、通常のイベントループでポインター入力とバッキング変更を受ける。親窓への入力をウィンドウの所属で制限する。試作中は独立窓の表示中に親窓の再生が始まることがあり、Timerで繰り返しモーダルイベントを配送した構成ではAddボタンの押下後に解放が届かない試行もあった。候補ではMuteの親窓の再生ボタンとCommand＋Eが届かず、Transport Runは0のままだった。StylePlayerではAboutからの復帰とタイトルの移動を確認した。[共用モーダル](../../apps/desktop/src/appearance/AppKitModalWindow_mac.mm) · [親窓への入力](../../local/juce-retirement-dec01/appkit-mute-remap-window-proof.d4w61y18/mute-remap-modal-single-event-blocking-en2/) · [StylePlayerのAbout](../../local/juce-retirement-dec01/appkit-styleplayer-modal-proof.w6k1ic38/modal-single-menu-en2/) · [タイトルのドラッグ](../../local/juce-retirement-dec01/appkit-styleplayer-modal-proof.w6k1ic38/modal-single-drag-en2/)

MuteのRemap PChannelは同じ画面で2×→1×→2×を往復した。1×の直前に描画障害を注入し、旧フレームを保持したログ、1×での新規描画と343×122 pxの診断PNG、2×へ戻ったログを照合した。宛先0の警告、宛先6への変更、Undo／Redo、保存と別起動も確認した。倍率の異なる物理画面間の移動は統合試験へ引き継ぐ。[倍率と診断](../../local/juce-retirement-dec01/appkit-mute-remap-window-proof.d4w61y18/mute-remap-modal-single-backing-abc-en2/) · [編集と別起動](../../local/juce-retirement-dec01/appkit-mute-remap-window-proof.d4w61y18/mute-remap-modal-single-resize-abc-en2/)

## リンク監査

展開候補と再リンクの `__TEXT,__text` は `1bf6b932c43e1b3d11bed9eb8aebc99ac8f9a9898a49166587e606a59b2589c8` で一致した。描画専用37オブジェクトのJUCEヘッダーは0件。標準のリンク入力は `juce_graphics` 18、`juce_gui_basics` 5、`juce_audio_processors_headless` 3だった。実際のリンク行に載るアプリ側のオブジェクトでは、JUCEのウィンドウを直接参照するものが17、Graphicsが8、メニューが13だった。ウィンドウを間接参照する経路は個別に追う。[リンク監査](../../local/juce-retirement-dec01/appkit-modal-and-new-file-proof.dfEDoM9V/linkage/summary.json) · [オブジェクト別の参照](../../local/juce-retirement-dec01/appkit-modal-and-new-file-proof.dfEDoM9V/linkage/direct-juce-gui-imports.json)

CT2000X8の保管先で候補253ファイル、操作・音声と監査の試験資料1,166ファイルのハッシュと展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-pchannel-new-file-modal-2026-12-03.tsv)
