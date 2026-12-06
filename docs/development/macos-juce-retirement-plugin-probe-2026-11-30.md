# GUIなしプラグインホストの先行試験

2026-11-30。段階1と並行し、固定JUCE 9.0.5から `juce_audio_processors_headless` をリンクした独立arm64 Releaseを試験した。ホスト側のビューを接続する試験にはAppKitをリンクした。プローブのコンパイルコマンド、リンクマップ、未stripのシンボルに `juce_graphics`、`juce_gui_*`、JUCEのGraphics・Font・ComponentPeer・汎用プラグインエディターに一致する項目は0件。動的依存は `otool -L` で別に照合した。プラグイン自体の描画はプラグインバンドルの所有。[段階5](../plans/macos-juce-rendering-retirement-plan.md#実施順と受入条件) · [先行製品のVST3汎用・専用窓](macos-reskia-plugin-editors-2026-11-29.md)

| 実行ファイル | SHA-256 |
| --- | --- |
| 独立プローブ | `2aae65086ed03736c00bb0c8f9fb0977ac276f86cb709e3f993690eb6efca027` |
| VST3・Parameter Probe | `a6218689ebf4a70b8855b4d49e2a495fbc54db4655ec1a44e79770f0228a2c3f` |
| VST3・Editor Probe | `ecd620dd454ba088f06fd15bbac3b979bb0aa44564d59a9a6b4824d999c13e3e` |
| AU・Parameter Probe | `976ceaafb7b075e9bd6ebed7dc96bae368ec2a02b87f2bdbe8d9c61510dca9e4` |
| AU・Editor Probe | `9fc715aec18dfea595c429adda4e5fcd35c10122b6e602029895f0a61aa9620f` |

VST3は既存の合成フィクスチャを使用。AUは同じ試験用ソースでプラグイン形式をAUに変更して `aumu,Prp1,PrSt` と `aumu,Pre1,PrSt` を構築した。ユーザーのAU Componentsフォルダーでの登録列への反映はその試行で確認できず、一時コピーは作業領域に回収した。確定試行では `CFBundle` のファクトリーを同じプローブ内で `AudioComponentRegister` してOSの登録とインスタンス生成を行った。4素材とも48 kHz・512フレームで、Probe Level 0.2→0.65→0.1の後に状態を再適用すると0.65、MIDIノートでピーク0.65を得た。ブロック処理と同一プロセス内の状態検証。Core Audioのデバイス出力、製品の別起動、範囲WAVは後続。[先行フィクスチャの来歴](macos-reskia-plugin-editors-2026-11-29.md#水平スライダーのクラシック描画)

- **AU**。headless側の `getAudioUnitClient()->getAudioUnitHandle()` から、演奏と状態復元に使用した同一Audio Unitの `kAudioUnitProperty_CocoaUI` を取得した。専用UIのフィクスチャで `AUCocoaUIBase` を使い、返されたNSViewのattach・display・removeを確認した。汎用フィクスチャでは専用NSViewを取得できず、パラメーターの読取・書込・状態復元は成立した。AUv3の非同期View Controllerと製品のホスト窓は未試験。[JUCEが公開するAudioUnitClient](../../third_party/JUCE/modules/juce_audio_processors_headless/utilities/juce_AudioPluginExtensions.h#L96)
- **VST3**。headless側の公開APIは `IComponent` を取得した。2素材ともこれへの `IEditController` queryは失敗し、別コントローラーのclass IDの取得は成功した。既存headlessインスタンスが所有する別コントローラーを取得する公開入口は固定版のヘッダーで確認できなかった。別のSDK試行ではプラグインのfactoryから同じ試行のcomponentとcontrollerを生成・相互接続し、専用 `IPlugView` を `kPlatformTypeNSView` でattach。子ビュー1、420×128 ptを確認してremoveした。製品で専用ビューを提供するVST3は、componentとcontrollerを同じSDKホストが保持する方式を次に試す。SDK試行はビュー接続・切断を対象とし、このホストでの音声設定・パラメーター同期・状態保存は次の試験。[固定版のVST3Client](../../third_party/JUCE/modules/juce_audio_processors_headless/utilities/juce_AudioPluginExtensions.h#L87) · [既存のプラグイン窓](../../apps/desktop/src/appearance/PluginInstruments.cpp)

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/plugin-probe/` の `host-source/`、`fixtures-source/`、`probe-materials.sha256`、`probe.linkmap`、`compile_commands.json`、`probe.symbols.txt`、`probe.otool.txt` と `*-final.txt`。次は製品側の汎用面を独立させ、PChannel割当から開閉・フォーカス復帰を確認する。UIのパラメーター・Bypass、製品での保存と別起動、再生と範囲WAVを両形式で照合する。

## 2026-12-01のVST3 SDK追試

同じ合成VST3 2素材を使い、SDKが生成・相互接続したcomponentとcontrollerで、ビューと音声処理を同じインスタンスに載せた。Editor Probeでは420×128 ptのAppKit子ビュー1個を追加して解除し、Parameter Probeではビューを取得できない状態で音声・状態処理を検証した。48 kHz・32-bit float・512フレームでノートとProbe Levelの変更を渡し、両素材でピーク0.65→0.0999998→0.649994を得た。64バイトのcomponentの状態を0.65の時点で保存し、再適用後のcontrollerでも0.65を確認した。別プロセスに状態ファイルを渡すと両素材でcontrollerとピークを0.65に復元し、専用ビューの接続と解除も再現した。[専用版の保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/plugin-probe/sdk-audio/Editor-save.log>) · [専用版の別起動](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/plugin-probe/sdk-audio/Editor-restore.log>) · [汎用版の保存と復元](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/plugin-probe/sdk-audio/>)

追試したarm64 ReleaseのSHA-256は `ee6790ea466c6ddc288bc203d7562a48cb6d53725cfc7c0a4c233b7d6a085b07`。各状態ファイルのSHA-256は `cb292efc174d862725f1c11861412521a8dac791f676da8fbafc2cb27c88ed94` だった。コンパイルコマンド、リンクマップ、未stripのシンボルで `juce_graphics`、`juce_gui_*`、`GenericAudioProcessorEditor`、`ComponentPeer` の一致は0件。`otool -L` でAppKitとOSの音声サービスを確認した。外部プラグイン内の描画はプラグインの所有となる。[ハッシュと各監査結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/plugin-probe/sdk-audio/>)

続く候補 `b2dffed43d7b958b6bcb722751baf0f3ab337ee6a43b73124ac0315f95668b78` では、controllerから `kIsBypass` のIDを取得し、同じ処理キューへ渡した。両素材でBypass中のピークは0、解除後は0.649989だった。別プロセスでの復元、ビュー接続・解除とビルド監査も同候補で再試験した。[Bypassを含む候補・ソース・実行ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/plugin-probe/sdk-audio/bypass/>)

プローブの `sdk-vst3` に各bundleパス、`save` と状態ファイルを渡し、別の実行で同じbundleとファイルを `restore` に渡す。入力はSDKのイベントとパラメーターキューを使った。専用ビューからの編集通知とフォーカス復帰、汎用画面でのパラメーター編集、製品のPChannel割当・Bypass・プロジェクト保存、Core Audioと範囲WAVは製品経路で引き続き検証する。[プローブのソースとビルド設定](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/plugin-probe/sdk-audio/bypass/source/>)

## 2026-12-02の製品汎用エディター比較基準

候補 `6071c62f1b0e21f85d3a4cfcbfe58f45f149ff4c7b913d007e86b4b16ba678e8` で、既存の保存Projectの作業コピーからPChannel 1の汎用画面を開いた。署名確認済みの合成VST3はユーザー用インストール先の専用一時ディレクトリに配置し、試験終了後に作業領域へ回収した。作業コピーの `pvst` ではプラグインファイルのパスをこの一時配置へ置き換え、保存済み状態を使用した。両窓とも英語2×で428×153 ptだった。

Parameter Probe（`a6218689…`）では、Probe LevelのAX値0.6500000と表示0.65、BypassのOffを記録した。Routing Probe（`9f1c3b0a…`）ではBypassのOnを記録した。タイトルバーから閉じた直後に、両方とも割当窓のOpen Editorへフォーカスが戻った。開閉後のProjectとSegmentは、パスを調整した試験入力と全バイト一致した。この候補をVST3の汎用パラメーター面を製品描画へ移す際の比較基準にする。AUの汎用面と両形式の専用ビューには、上記のSDK／OSプローブと製品側で追加の照合が残る。[Parameter Probeの汎用画面・状態・フォーカス](../../local/juce-retirement-dec01/plugin-generic-baseline-parameter/) · [Routing ProbeのBypass・フォーカス](../../local/juce-retirement-dec01/plugin-generic-baseline-bypass/)

## 2026-12-02の汎用画面の再試験

候補 `920df4dc…` は汎用画面をAppKit窓とReskiaの描画面に接続した。Window ServerとAXを照合すると、同じタイトル・矩形のAppKit窓とJUCEのトップレベル窓が各1件出ていた。ホストの関連コンポーネントをpeer作成前に設定し、ウィンドウのスタイルフラグを揃えた。スライダーの入力領域は先行と同じ168×20 ptに揃えた。[修正前のWindow Server一覧](../../local/juce-retirement-dec01/plugin-parameter-editor-recheck3-parameter/editor-windows.json) · [ホストの実装](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [パラメーター描画](../../apps/desktop/src/appearance/PluginParameterEditor.cpp)

修正版のアドホック署名済みarm64 ZIPを新規展開し、署名を検証した。ZIPのSHA-256は `ce4b8d497d3c10aea3c178d01f19d3d3f3278a71b73ef3e3c85bb43a728ab51d`、実行ファイルは `3246eaaf88c261380f16843a04bf58aa2021a976b826c843c4407e6207c384cf`。標準構成の160件、比較構成の159件のCTestが通過した。[候補](../../local/juce-retirement-dec01/plugin-parameter-retest.CbyH75/sha256) · [標準CTest](../../local/juce-retirement-dec01/plugin-parameter-retest.CbyH75/release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/plugin-parameter-retest.CbyH75/compat-ctest.log)

英語1280 pt・2×でParameter Probeを割当から開き、Window ServerとAXの窓が各1件、428×153 ptであることを確認した。Probe Levelの0.65をスライダーで0.50に変更し、閉じた直後にOpen Editorへフォーカスが戻った。変更はProjectのみに入り、別プロセスでも0.50を読み取った。`--snapshot-plugin-parameters` でAppKit窓内容のPNGを採取した。[Window ServerとAX](../../local/juce-retirement-dec01/plugin-parameter-retest-verified-en-2-parameter/initial-editor-windows.json) · [診断PNG](../../local/juce-retirement-dec01/plugin-parameter-retest-verified-en-2-parameter/diagnostic.png) · [別起動](../../local/juce-retirement-dec01/plugin-parameter-retest-verified-en-2-parameter/restored-editor.ax)

同じ条件でRouting ProbeはBypassをOn→Offに変更し、Open Editorへのフォーカス復帰、Project保存、別起動でのOffを確認した。48 kHzのCore AudioはParameter ProbeとRouting Probeでそれぞれピーク0.50と0.200554、停止後はいずれも0だった。ビルドを並行した試行ではRouting Probeで描画・演奏試験中に音声処理の締切超過を2件観測した。ビルドと分けた両素材の再試験は締切超過・外部コールバック欠落とも0件。0〜3,072 tickのWAVのSHA-256はParameter Probeが `b231dbf6475eca845acab9765fa21733f9879ee3d5cc01e35a36713a68d322c5`、Routing Probeが `b3ac4933a6b7efdfc7f62cc31937f76d5326658749bfa36bf499c170b44ef9f1`。[Parameter Probeの再試験](../../local/juce-retirement-dec01/plugin-parameter-retest-quiet-en-2-parameter/) · [Routing Probeの再試験](../../local/juce-retirement-dec01/plugin-parameter-retest-quiet-en-2-bypass/)

先行候補 `6071c62f…` で同じ値へ変更して保存し、別起動の値とCore Audioを確認した。0〜3,072 tickのWAVは両素材とも候補 `3246eaaf…` と全バイト一致した。先行の英語2×と新候補のAX矩形はスライダー・Bypassとも同じ。英語2×の初期画面のうち、右端のOS窓が重なった箇所を除く内容157,776画素で比較すると、差はParameter Probeで13,112画素、Routing Probeで10,522画素だった。文字幅・輪郭、枝線の終端とボタンの描画を含む。[先行Parameter Probe](../../local/juce-retirement-dec01/plugin-parameter-retest-reference2-en-2-parameter/) · [先行Routing Probe](../../local/juce-retirement-dec01/plugin-parameter-retest-reference2-en-2-bypass/)

日本語900 pt・1×から2×→1×へ往復し、`PRODUCER_PLUGIN_PARAMETER_SURFACE_FAILURE=resize` で直前フレーム保持を両素材で記録した。復旧後に同じ値への変更・保存・別起動、48 kHzの再生・停止を確認した。初回失敗、列挙型の選択、AU汎用と両形式の専用面は引き続き製品経路で照合する。[日本語1×のParameter Probe](../../local/juce-retirement-dec01/plugin-parameter-retest-release-ja-1-parameter/) · [日本語1×のRouting Probe](../../local/juce-retirement-dec01/plugin-parameter-retest-release-ja-1-bypass/)

## 2026-12-02のAU製品比較基準

保存済みの2つの合成AUは検証用コピーだけ署名を更新した。一時配置中も `auval -a` に現れず、個別の `auval -v` もコンポーネントを取得できなかった。一時配置は外部作業ディスクへ回収した。先行の独立プローブと同じ `AudioComponentRegister` の登録を、検証専用ライブラリから製品候補のプロセス内で行った。製品バンドルやOS全体の登録設定へ試験用のコードは追加していない。[署名と登録試験](../../local/juce-retirement-dec01/plugin-au-registry.ByzEMz/) · [製品プロセスの起動ログ](../../local/juce-retirement-dec01/plugin-au-registry.ByzEMz/producer-smoke.txt)

候補 `f52b46b5…` ではPChannel割当のScanとAssignから両AUを開き、割当を保存した。Parameter ProbeはOSのAU汎用面（窓522×128 pt）、Editor ProbeはプラグインのCocoaビュー（窓420×156 pt）で、両方の初期値は0.20だった。試験は英語1280 pt・2×で実施した。[AUの汎用画面](../../local/juce-retirement-dec01/au-baseline-producer-parameter-probe/) · [AUの専用画面](../../local/juce-retirement-dec01/au-baseline-producer-editor-probe/)

## 2026-12-02のAU汎用面とCocoaビュー

標準のOpen Editorから、汎用AUは製品のReskiaパラメーター画面、専用Cocoaビューは再生中と同じAudio Unitから取得してAppKitの `NSWindow` へ直接接続する。専用ウィンドウを閉じるとプラグインのビューを取り外し、状態を保存して割当窓のOpen Editorにフォーカスが戻る。AUv3の非同期View Controllerを提供するAUは既存経路を使用する。`AudioUnitEditor_mac.mm` のコンパイル依存にはJUCE headless音声のヘッダーが入り、JUCE graphics・GUIのヘッダーは0件だった。[AppKitホスト](../../apps/desktop/src/appearance/AudioUnitEditor_mac.mm) · [割当入口](../../apps/desktop/src/appearance/PluginInstruments.cpp)

アドホック署名済みarm64 ZIP `b6264c0b463dcfb568c2c2dfe28311ffce55a9bcdb05900296d5e30097dbee15` を新規展開し、署名を検証した。実行ファイルは `534daa50bca985d10664bc4fddbb504a09f70555375ad0b32502e6772a64f7c7`。標準160件と比較構成159件のCTestが通過した。[候補](../../local/juce-retirement-dec01/plugin-au-editor.zKeMNj/priority-sha256) · [標準CTest](../../local/juce-retirement-dec01/plugin-au-editor.zKeMNj/priority-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/plugin-au-editor.zKeMNj/priority-compat-ctest.log)

英語1280 pt・2×の通常の割当入口から、両素材で割当・開閉、フォーカス復帰、編集値の保存・別起動を確認した。Parameter Probeは窓428×153 ptの製品の汎用面で0.20→0.50。Editor Probeは先行と同じ420×156 ptの専用窓で0.20→0.60。専用面ではプラグインのラベルとスライダーのAX矩形も先行と一致した。両素材とも48 kHzのCore Audioで保存値と同じピーク、停止後0、締切超過と外部コールバック欠落0件を得た。0〜3,072 tickのWAVは素材ごとに先行と全バイト一致した。SHA-256は汎用が `b231dbf6475eca845acab9765fa21733f9879ee3d5cc01e35a36713a68d322c5`、専用が `aaed04f65af474d22904e0ef44f95dcc79cd39d4da41b926986852e572b093a9`。AUv3、VST3 SDKの専用ビュー、製品の音声ホスト全体の静的リンク除去を引き継ぐ。[汎用の候補](../../local/juce-retirement-dec01/au-new-final-producer-parameter-probe/) · [専用の候補](../../local/juce-retirement-dec01/au-new-final-producer-editor-probe/) · [汎用の先行](../../local/juce-retirement-dec01/au-reference-final-producer-parameter-probe/) · [専用の先行](../../local/juce-retirement-dec01/au-reference-final-producer-editor-probe/)

## 2026-12-02のAUv3の非同期ビュー

標準構成のAudio Unit形式を音声専用の `AudioUnitPluginFormatHeadless` へ切り替えた。AppKit窓は演奏用Audio Unitの `kAudioUnitProperty_RequestViewController` を使い、完了時はメインキューでコントローラーを設置する。待機中に閉じた窓や破棄した窓の応答は無視する。コントローラーが返らなければ、同じAudio Unitを製品の汎用パラメーター画面へ接続する。AUv2のCocoa経路も同じAppKit側に保持した。[AppKitホスト](../../apps/desktop/src/appearance/AudioUnitEditor_mac.mm) · [登録形式](../../apps/desktop/src/playback/PluginRack.cpp) · [AppleのAUv2ホストからの拡張ビュー取得](https://developer.apple.com/documentation/audiotoolbox/hosting-audio-unit-extensions-using-the-auv2-api?language=objc)

署名済みarm64 ZIP `9b410af92db376a683d0f139d3352343d1169402908d87a97b15a47c4deb6ddb` を展開し、実行ファイル `2a1bd77c45fe0bf66d52b2bcbfc2728bf0028d7fcedf2e180783e42236816ed7` の署名を検証した。標準160件と比較構成159件のCTestが通過した。[候補のハッシュ](../../local/juce-retirement-dec01/plugin-auv3-editor.HPLXmD/sha256)

実行プロセス内で `AUAudioUnit.registerSubclass` を使って実際のAUv3を登録した。独立プローブで `IsV3AudioUnit` と書き込み可能なビュー要求属性を確認した。試験素材はビューを1200 ms後に作業キューから返す。PChannelの通常のScan、Assign、Open Editorから待機窓が出ること、応答前に閉じて応答後も窓が出ないこと、割当窓へのフォーカス復帰、再度開いた窓へのビュー設置を確認した。ビュー返却なしは汎用面に復帰した。両経路で0.20→0.50の保存と別起動を確認し、48 kHzのピーク0.50、停止後0、締切超過と外部コールバック欠落0件を得た。[独立プローブと素材](../../local/juce-retirement-dec01/plugin-auv3.tbOjmw/) · [専用ビューと待機中の閉鎖](../../local/juce-retirement-dec01/auv3-state-close-pending/) · [汎用への復帰](../../local/juce-retirement-dec01/auv3-state-nil/)

0〜3,072 tickの範囲WAVは両経路と、専用ビューで保存した同じプロジェクトを先行候補で再度書き出した結果が全バイト一致した。SHA-256は `756495deaf35ccd96730b42aa5b0ae6996957316812b6bb030b26eb068c912b1`。先行候補は作業キューからの応答時にGUIを作成して例外終了し、メインキュー応答に変更した際のウィンドウは128×128 ptでコントロールがクリップされた。このためWAV比較は同じ保存プロジェクトを使った。アプリ拡張として別プロセスに載るAUv3とVST3 SDKの専用ビューを後続の確認に残す。[先行候補でのWAV再書き出し](../../local/juce-retirement-dec01/plugin-auv3.tbOjmw/reference-replay/) · [先行候補の応答ログ](../../local/juce-retirement-dec01/auv3-reference/baseline-runtime.log) · [先行候補のウィンドウ](../../local/juce-retirement-dec01/auv3-state-reference/au-editor.frame)

## 2026-12-02のPChannel割当窓

標準Releaseの割当窓をAppKitで表示し、背景・ラベル・一覧と選択・ボタンをReskiaで描いた。一覧とスクロールバーは行位置と入力を既存のListBoxから受け取る。PChannelはAppKitの数値欄、InstrumentはReskiaの欄とAppKitの候補パネルを使用する。診断出力 `--snapshot-plugin-assignment` はAppKit窓の内容を採取する。JUCEの割当窓・一覧・数値欄の旧描画は比較構成で使う。[割当窓の実装](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [実行入口](../../apps/desktop/src/Main.cpp)

アドホック署名済みarm64 ZIP `4a0d0fe2d59af7dd64632afab76034aa3d5825d8d2731c0c59a0e2aa659da5a6` を新規展開した。実行ファイルのSHA-256は `bd3b8494e9442172275e832eda4b64be86c7680c814ce8719742c5341542b0a2`。標準160件、比較159件のCTestが通過した。[候補](../../local/juce-retirement-dec01/plugin-assignment.ZfcxHd/sha256) · [標準CTest](../../local/juce-retirement-dec01/plugin-assignment.ZfcxHd/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/plugin-assignment.ZfcxHd/compat-ctest.log)

英語2×で `Rack comparison.pro` を開き、Add-Ins→Plug-in InstrumentsでScanした。PChannelの7をTabで確定してInstrumentへ移り、続く9の入力をEscで取り消した。PChannel 1へ戻してAppKitの候補から合成AUv3を選び、AssignとOpen Editor、遅延応答前の閉鎖と再表示を確認した。0.20→0.50の変更、Open Editorへのフォーカス復帰、Project保存・別起動とCore Audioの再生・停止を確認した。48 kHzでピーク0.50、停止後0、締切超過・外部コールバック欠落0件。0〜3,072 tickのWAVは先行の同じ保存状態と全バイト一致した。[入力とフォーカス](../../local/juce-retirement-dec01/auv3-assignment-native-1/channel-tab.focus) · [診断PNG](../../local/juce-retirement-dec01/auv3-assignment-native-1/diagnostic.png) · [再起動と範囲WAV](../../local/juce-retirement-dec01/auv3-assignment-native-1/)

英語1×の `PRODUCER_PLUGIN_ASSIGNMENT_SURFACE_FAILURE=initial` ではAppKitの状態表示後に、PChannel 7を割り当ててRemoveし、PChannel 1の割当と保存・別起動を完了した。0〜3,072 tickのWAVは通常操作と全バイト一致した。長い割当一覧のスクロールと未導入のインストゥルメントは製品統合試験に引き継ぐ。[初回失敗の実行ログ](../../local/juce-retirement-dec01/auv3-assignment-native-fault/baseline-runtime.log) · [復旧後の割当、RemoveとWAV](../../local/juce-retirement-dec01/auv3-assignment-native-fault/)

同じ候補で2×→1×→2×と切り替え、`PRODUCER_PLUGIN_ASSIGNMENT_SURFACE_FAILURE=resize` で直前のReskiaフレームを保持した。復旧後にPChannel入力、割当と開閉、保存・再演奏を再現した。範囲WAVは通常操作・初回失敗の両試行と全バイト一致した。[倍率変更の実行ログ](../../local/juce-retirement-dec01/auv3-assignment-native-resize-2/baseline-runtime.log) · [倍率と再試験の証拠](../../local/juce-retirement-dec01/auv3-assignment-native-resize-2/)

## 2026-12-02のVST3専用ビューと音声専用ホスト

標準のVST3形式を `VST3PluginFormatHeadless` に切り替えた。固定JUCEに含まれるheadless実装から、演奏中のcomponentと接続済みのcontrollerが作ったSDKの `IPlugView` を取得する。Appleの `NSView` に直接attachし、表示サイズとフォーカスはSDKの `IPlugFrame` とAppKitのウィンドウで扱う。閉じると `removed` と `setFrame(nullptr)` で解除する。専用ビューを取得できない場合は製品のReskia汎用画面を開く。既存の `VST3PluginState` のcomponentとcontrollerの状態を同じheadless実装で復元・保存する。[VST3専用画面](../../apps/desktop/src/appearance/Vst3Editor_mac.mm) · [PChannelの入口](../../apps/desktop/src/appearance/PluginInstruments.cpp)

署名済みarm64 ZIPのSHA-256は `1d3898dcca83c1d145ffeb071885839ad779a78aa25bc246c372f21930a91201`、新規展開した実行ファイルは `ee83327f9bea5ccb05309dee79bbdd3c31cc313c960bc8061ce06020b0a4fea0`。標準160件と比較159件のCTestが通過した。標準実行ファイルのリンク入力は `juce_audio_processors_headless` を使い、GUI付き `juce_audio_processors` は比較構成に限定した。VST3専用窓のコンパイル依存でJUCE graphics・GUIのヘッダーは0件。標準実行ファイルの未stripシンボルで `GenericAudioProcessorEditor` と `VST3PluginWindow` は0件だった。[候補](../../local/juce-retirement-dec01/vst3-appkit-candidate.IggwHe/sha256) · [リンク入力](../../local/juce-retirement-dec01/vst3-appkit-candidate.IggwHe/desktop-link.txt) · [ヘッダー依存](../../local/juce-retirement-dec01/vst3-appkit-candidate.IggwHe/vst3-editor-deps.txt) · [未stripシンボル](../../local/juce-retirement-dec01/vst3-appkit-candidate.IggwHe/desktop-symbols.txt)

英語2×で、既存の `Rack comparison.pro` からEditor Probeの専用面を開いた。保存されていた0.65を読み取り、プラグインの数値操作で0.50へ変更した。専用画面は1窓で、先行候補と同じ横420 ptだった。閉じた直後のOpen Editorへのフォーカス復帰、Project保存、別起動での0.50、48 kHzの再生と停止を確認した。0〜3,072 tickのWAVは旧ホストで同じ編集をした結果と全バイト一致し、SHA-256は `b231dbf6475eca845acab9765fa21733f9879ee3d5cc01e35a36713a68d322c5`。VST3の音声処理と状態の実装を共有し、比較では同じ署名済みプラグインを一時配置して回収した。[新候補の操作と保存](../../local/juce-retirement-dec01/plugin-headless-appkit-en-2-dedicated/) · [旧ホストの比較結果](../../local/juce-retirement-dec01/plugin-headless-reference-en-2-dedicated/)

Parameter Probeの汎用画面で0.65→0.50、Routing ProbeでBypass On→Off、フォーカス復帰、保存・別起動を再試験した。両素材とも範囲WAVは先行と全バイト一致した。専用面を含む3素材の48 kHz試験は停止後0、締切超過・外部コールバック欠落0件だった。[Parameter Probe](../../local/juce-retirement-dec01/plugin-headless-appkit-en-2-parameter/) · [Routing Probe](../../local/juce-retirement-dec01/plugin-headless-appkit-en-2-bypass/)

Editor Probeの作業コピーにサイズ変更ボタンを追加し、プラグイン側のSDK要求でAppKitの内容が420×128 ptから540×160 ptへ拡大し、再度の要求で元のサイズへ戻ることを確認した。この素材でも0.50を保存・別起動し、48 kHzの再生と停止を確認した。範囲WAVはサイズ変更を加える前の素材と全バイト一致した。利用者が窓枠をドラッグする場合の制約と、別プロセスのAUv3拡張は統合試験に引き継ぐ。[署名済み検証素材とソース](../../local/juce-retirement-dec01/vst3-appkit-candidate.IggwHe/resize-fixture.7EACkd/) · [ウィンドウの矩形・再演奏・WAV](../../local/juce-retirement-dec01/plugin-headless-scalable-en-2-dedicated/)

同じ候補で同一プロセス内に登録した合成AUv3を再試験した。遅延応答前の閉鎖と再表示、ビュー返却がない場合の汎用面、0.50の保存と別起動後の再演奏を確認した。両方の範囲WAVは先行と全バイト一致した。[遅延応答と閉鎖](../../local/juce-retirement-dec01/auv3-audio-headless-close-pending/) · [ビュー返却なし](../../local/juce-retirement-dec01/auv3-audio-headless-nil/)

## 2026-12-02のVST3列挙入力と初回描画の復旧

合成VST3が3択の表示ラベルをcontrollerから返す一方で、固定JUCEのheadlessパラメーターが候補文字列の配列を提供しないことを実機で確認した。旧候補の汎用画面では `Probe Mode` が数値スライダーになった。修正版はSDKが一覧を指定する場合、または離散値のラベルに名前が含まれる場合に、各段階の一意なラベルをReskiaのコンボとAppKit候補へ渡す。候補の選択を正規化した位置に変換し、数値表示だけの離散パラメーターはスライダーで扱う。[旧候補のAX](../../local/juce-retirement-dec01/plugin-enum-headless-initial-en2/opening-editor.ax) · [汎用パラメーターの実装](../../apps/desktop/src/appearance/PluginParameterEditor.cpp) · [SDKの一覧フラグ](../../apps/desktop/src/appearance/Vst3Editor_mac.mm)

署名済みarm64 ZIPのSHA-256は `4e98553bf66fa46efa388b877fc6b6d755f151f94658b94c82509e6e53cf3588`、新規展開した実行ファイルは `555d3044b5b2166078a1a0a53a9c343ef4ce7c6efc7fdab314ce7e70c06fb8cf`。標準160件と比較159件のCTestが通過した。英語2×で `PRODUCER_PLUGIN_PARAMETER_SURFACE_FAILURE=initial` によりAppKitの状態表示を記録し、診断PNGと復旧後にFull・Half・Silentの一覧を確認した。Esc後のFull、Halfへの変更、Open Editorへのフォーカス復帰、保存と別起動でのHalf、数値の `Probe Steps` がスライダーであることを確認した。[候補](../../local/juce-retirement-dec01/plugin-enum-choices.ZQLZXh/sha256) · [署名済み検証素材](../../local/juce-retirement-dec01/plugin-enum-choices.ZQLZXh/test-fixture.D6W2ex/) · [診断PNG](../../local/juce-retirement-dec01/plugin-numeric-enum-en2/diagnostic.png) · [復旧ログ](../../local/juce-retirement-dec01/plugin-numeric-enum-en2/edit-runtime.log) · [別起動のAX](../../local/juce-retirement-dec01/plugin-numeric-enum-en2/restored-editor.ax)

Core Audioの48 kHz再生でHalfのピーク0.325000、停止後0、締切超過と外部コールバック欠落0件を確認した。48 kHzステレオ16ビットの書き出しでは、試験プラグイン単独の先頭24,000フレームでPCMピークが21,299から10,650へ変わった。Halfを2倍したときの成分差は最大1だった。他の楽器だけが鳴る次の48,000フレームは全サンプル一致した。[Core Audio](../../local/juce-retirement-dec01/plugin-numeric-enum-en2/core-audio.json) · [PCMの独立比較](../../local/juce-retirement-dec01/plugin-numeric-enum-en2/pcm-comparison.json)

同じ候補で専用VST3の右下の窓枠をドラッグした。プラグインが指定した最小内容寸法400×120 ptに制限され、プラグイン側の要求で420×128 ptへ戻った。Probe Levelの0.50を保存して別起動し、48 kHzの再生と停止を確認した。範囲WAVはプラグイン側のサイズ変更だけを行った先行試験と全バイト一致した。[手動リサイズの実行結果](../../local/juce-retirement-dec01/plugin-manual-size-en2/) · [最小寸法の記録](../../local/juce-retirement-dec01/plugin-manual-size-en2/host-constrained-size.frame)

## 2026-12-02の別プロセスAUv3

合成の `Producer AUv3 Probe` を親アプリ内の `com.apple.AudioUnit-UI` 拡張にした。親アプリを一時登録する手順で `auval` の別プロセス認識と検証成功を確認した。`ead2b470…` の英語2×で `Rack comparison.pro` のPlug-in InstrumentsからScan、PChannel 1へのAssign、Open Editorを実行し、ホストPID 33686と拡張ビューPID 33742を採取した。専用ビューで0.20→0.50に変更し、閉じるとOpen Editorにフォーカスが戻った。Projectの保存バイトからAudio Unitの状態を独立に復号し、0.50を確認した。試行ごとに合成プラグインの一時登録を解除した。[Appleのパッケージ手順](https://developer.apple.com/documentation/avfaudio/creating-custom-audio-effects) · [拡張のOS検証](../../local/juce-retirement-dec01/plugin-auv3-extension.ulPX6F/tagged-component.txt) · [製品操作とPID](../../local/juce-retirement-dec01/auv3-out-of-process-en2-active/extension-pids.json) · [独立状態検査](../../local/juce-retirement-dec01/plugin-auv3-extension.ulPX6F/assigned-state-verified.json)

OSから返るビューの製品コールバックだけを検証用ライブラリで1.9秒遅らせた。待機窓を閉じた0.661秒後にコールバックを配送し、窓が復活しないこととOpen Editorへのフォーカス復帰を確認した。再度開くと拡張の専用ビューが表示され、0.50を保存できた。遅延の仕掛けは製品候補の外に置いた。[遅延の検証コード](../../local/juce-retirement-dec01/plugin-auv3-extension.ulPX6F/delay-remote-reply.mm) · [待機中の閉鎖と配送の時刻](../../local/juce-retirement-dec01/auv3-out-of-process-en2-forward/pending-delivery.json) · [遅延後の専用ビュー](../../local/juce-retirement-dec01/auv3-out-of-process-en2-forward/au-edited.ax)

保存Projectを遅延用ライブラリなしで別起動した。ホストPID 35369と拡張ビューPID 35379で0.50を復元し、閉じた後にOpen Editorへ戻った。48 kHzのCore Audio callbackでピーク0.50、Stop後0、締切超過と外部コールバック欠落0件を確認した。[別起動のPIDと表示](../../local/juce-retirement-dec01/auv3-out-of-process-en2-replay/extension-pids.json) · [再演奏](../../local/juce-retirement-dec01/auv3-out-of-process-en2-replay/core-audio-playing.json) · [停止後](../../local/juce-retirement-dec01/auv3-out-of-process-en2-replay/core-audio.json)

起動と同時に範囲書き出しを指定した回で停止を再現した。スタック採取ではメインスレッドがAUv3を初期化しながらCore Audioのデバイスロックを待ち、Core Audioの出力スレッドがJUCEのコールバックロックを待っていた。`AudioPlayer::setInstrumentRack` は共有音源が再生されないよう旧ラックを一時的に外し、コールバックロックの外で置換ラックを準備する。準備中に機器の設定が変わった場合は新しい条件で準備し、置換に失敗した場合は旧ラックの復元を試みる。[停止時のスタック](../../local/juce-retirement-dec01/auv3-out-of-process-en2-replay/export-with-wait.threads.txt) · [ラック交換](../../modules/engine/src/audio_player.cpp#L469)

修正候補 `dbfd179bc3b56bbb47d461831d26f3db972a9fcd6a623ae6a0f306fb8f410d94` で起動直後の書き出しを再試験した。0〜3,072 tickを48 kHzステレオ16ビット・96,000フレームに書き出し、同じ保存状態の先行波形と全バイト一致した。SHA-256は `756495deaf35ccd96730b42aa5b0ae6996957316812b6bb030b26eb068c912b1`。修正候補でも0.50を別起動で復元し、48 kHzで再演奏とStopを確認した。標準160件・比較159件のCTestが通過した。候補と記録をCT2000X8に保管した。[候補とハッシュ](../../local/juce-retirement-dec01/auv3-rack-lock.X17Qkr/sha256) · [範囲WAV](../../local/juce-retirement-dec01/auv3-rack-lock.X17Qkr/export/) · [別起動と再演奏](../../local/juce-retirement-dec01/auv3-out-of-process-en2-lock-live/) · [標準CTest](../../local/juce-retirement-dec01/auv3-rack-lock.X17Qkr/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/auv3-rack-lock.X17Qkr/compat-ctest.log)
