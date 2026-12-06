# DLS Instrumentの親画面と入力欄の描画退役

2026-12-02（日本時間）。DLS Instrumentの背景、枠、ラベル、状態欄、チェックボックス、操作ボタン、親ビューポートとスクロールバーをReskiaへ移した。音名と数値の13入力欄はAppKitで、値の検証と文書の履歴は既存のDLSコマンドで扱う。入力欄を子文書のpeer内に配置し、見える範囲をAXの矩形にも適用した。既存の鍵盤・Region・エンベロープとRegion Waveの描画面は親画面の前に配置する。[Instrumentパネル](../../apps/desktop/src/editors/DlsEditor.cpp) · [AppKit入力欄](../../apps/desktop/src/appearance/ClassicTextInput_mac.mm) · [NSViewの配置](../../apps/desktop/src/sequence/SequenceView_mac.mm)

## 候補と素材

署名済みZIPの新規展開済みarm64実行ファイルのSHA-256は `6c6b699f72e9afb97785bf75de7fe9c71746e5aa13b97b6d659f6eb86525ff2f`、ZIPは `6dffe182af34a760ab79d499b710430727be4a12ccd817658ff4a8eb34a376a5`。標準ReleaseのCTest 160件と比較構成159件が通過した。比較には `dbac8d55…` と `S3 Study.pro` の `S3 Collection.dlp` を使用した。Instrument 1のC5〜E5 Regionを試験ごとに別の作業コピーで開いた。[候補とハッシュ](../../local/juce-retirement-dec01/dls-panel-candidate.w3kfMp/sha256) · [標準CTest](../../local/juce-retirement-dec01/dls-panel-candidate.w3kfMp/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/dls-panel-candidate.w3kfMp/compat-ctest.log) · [素材のハッシュ](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/materials.sha256)

受入証拠793ファイルと標準候補132ファイルをCT2000X8へ複製し、全ファイルのSHA-256と展開アプリのコード署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-dls-instrument-panel-2026-12-02.tsv)

## 入力と文書の履歴

英語1280 pt、日本語900 ptの1×／2×で、MSBからLSBへTab、Shift＋TabでMSBへ戻る操作と、仮入力をEscで元に戻す操作を比較した。Root欄へD5を入力してReturnで確定し、グラフへフォーカスを移してUndoするとC5に戻り、保存したDLPは入力と一致した。DetailsとEditでCollection、Wave Poolへ切り替え、TreeでRegionへ戻った。EG1 Sustainを100.0%から80.0%に変更し、Undo／Redoと保存を確認した。[操作手順](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/panel.py) · [英語のRoot変更](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/accepted-en/root-edited.ax) · [日本語のSustain](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/accepted-ja/sustain-redone.ax)

独立RIFF検査で静的EG1接続の変更、Sustain 0.8、PCM・Region・その他のチャンクの保持を確認した。保存DLPは先行候補と全バイト一致し、SHA-256は `1512c2f031a06e9f1018a80b06e082219036eb26f834a5833671c93aa5d6e840` だった。Undo後に保存したDLPは入力と全バイト一致した。[保存RIFFの検査](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/final-riff.log)

## 画面、診断PNGと復旧

比較した25項目（英語）と21項目（日本語）で、先行候補とAXの値、位置、状態が一致した。比較領域の鍵盤・エンベロープ・Region Wave・背景は画素一致し、枠・入力の文字周辺に描画差が出た。日英の診断PNGと同じ画面状態の差は、鍵盤・Instrument上段・エンベロープと選択した入力欄で最大RGB 2階調だった。[英語のAXと画素](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/en-compared.txt) · [日本語のAXと画素](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/ja-compared.txt) · [英語の診断](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/en-diagnostic.txt) · [日本語の診断](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/ja-diagnostic.txt)

Instrumentと親ビューポートの2面でサーフェスの初回作成に失敗するとAppKitの状態表示が出た。2×から1×へ変更した際に作成を失敗させると、直前のReskiaフレームが保持された。再描画後に日英の通常試験と同じ入力、文書切替、Sustainの履歴と保存を確認した。[初回失敗](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/initial-final/runtime.log) · [倍率変更の失敗](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/resize-final/runtime.log)

720 ptの窓で、縦スクロールに伴ってMSBのy座標が241→135→241 ptに移り、SustainとReleaseを表示できた。横スクロールではPatchのx座標が462→336→462 ptと先行候補と同じように移動した。表示範囲から外れたMSBはAX上から消え、左端に戻すと再び表示した。Region Waveの一覧をEscで閉じてToneを保持し、Sustainの101.0%を確定すると範囲警告が出て100.0%に戻った。Regionを取り除いた試験コピーではMSBとSustainが使用でき、Root・Region Waveは空で無効だった。RootのAXロールはAppKitの無効なテキスト欄になった。[縦スクロール](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/narrow-final/narrow-bottom.ax) · [横スクロール](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/horizontal-final.log) · [範囲警告](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/narrow-final/invalid-warning.png) · [Regionなしの画面](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/checked-empty-final/empty-instrument.ax)

標準バイナリで親画面・ビューポートの直接描画シンボルとAppKit入力の接続を確認した。移行前のInstrumentパネルの描画名は0件だった。共用NSViewの配置の回帰として、同候補で独立Bandの通常表示と素材の一致を再確認した。[バイナリの照合](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/binary-routes.txt) · [Bandの再試験](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/band-regression/standalone/band-2x.png)

## 別起動と試聴

保存したDLPを別起動で開き、Sustain 80.0%を復元した。先行・最終候補ともにC5とC♯5の各押鍵で48 kHzのCore Audio callbackがDLSを24,705フレーム生成した。Stop後のピークは0で、ルーティング欠落、外部callback欠落、レンダー期限超過は0件だった。先行・最終候補の範囲WAV（tick 0〜3,072、48 kHz・16 bitステレオ、96,000フレーム）は全バイト一致し、SHA-256は `bc2b63a25814bf833fdb2673b000929c812698515e3d63dfaa4868a1ee5556ba` だった。物理出力の録音・聴取と物理ディスプレイ間の移動は最終統合試験へ引き継ぐ。[先行候補の試聴](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/keyboard-prior/keyboard-audio.json) · [最終候補の試聴](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/keyboard-final/keyboard-audio.json) · [範囲WAV](../../local/juce-retirement-dec01/dls-panel-proof.ZeIamv/final-wav.log)

## 次の比較基準

`S3 Study.pro` の2波形の `S3 Collection.dlp` でCollectionを開き、Instrument、Region、Sample / Loop、Envelope、PCM Editの親画面・入力欄・操作を移す。既存の4コンボ、Empty Instrument、`Empty Collection.dlp`、Alternate 660のループ、PCM、WAVの保存と別起動を比較する。作業コピーを用意し、Project、DLP、Segmentと空Collectionを先行ハッシュに照合した。[Collectionの4欄と比較手順](macos-juce-retirement-dls-collection-combos-2026-11-30.md) · [作業コピーのハッシュ](../../local/juce-retirement-dec01/dls-collection-proof.N3QTqB/materials.sha256)

## 2026-12-06の独立DLSの鍵盤とエンベロープ

独立DLS Instrumentの鍵盤とエンベロープの入力とAXをAppKitへ接続した。Region選択、右クリックメニュー、浮動Properties、白鍵・黒鍵の試聴を既存のDLS編集処理へ渡す。エンベロープをクリックしてもMSB欄にフォーカスが残る現象は先行候補でも再現した。エンベロープから文書へフォーカスが戻り、Root KeyとSustainのUndo／Redoが効くことを英語2×、日本語1×で確認した。日本語では初回描画障害からの復旧も試験した。共有ウィンドウの入力と保存も照合した。[鍵盤とグラフ](../../apps/desktop/src/editors/DlsEditor.cpp) · [先行候補の独立方式と試作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-keyboard-trial.nobwQP/live/>) · [日英の画面と保存](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-focus-accepted.gYeudu/live/>)

白鍵C5・黒鍵C♯5の日英4ケースでは、いずれも48 kHzのCore Audio callbackがDLSを24,705フレーム生成し、Stop後のピークは0だった。英語、日本語と先行の保存DLPは全バイト一致した。範囲WAVも全バイト一致し、48 kHz・16 bitステレオ96,000フレーム、SHA-256 `bc2b63a25814bf833fdb2673b000929c812698515e3d63dfaa4868a1ee5556ba` だった。[白鍵・黒鍵の試聴](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-focus-accepted.gYeudu/live/native-en2/keyboard-audio.json>) · [範囲WAV](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-focus-accepted.gYeudu/live/range-wav.txt>)

署名済みarm64実行ファイルSHA-256は `9a7a343eaa69351fd318083df38a01ca43ee67fe67fd354c74ea7dff025d6607`、ZIPは `bfe9793fe26498d36772a861109f648b5d0a048b81309cf4687b45bc65d8409d`。標準160件、比較159件のCTestと展開後の署名、監査用コードの一致を確認した。候補268ファイルと検証資料329ファイルを照合してCT2000X8へ保管した。[署名と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-focus-accepted.gYeudu/package/>) · [保管台帳](../../local/external-storage/juce-retirement-native-dls-focus-2026-12-06.tsv)

## 2026-12-06の独立DLS Instrumentの親スクロール

独立ウィンドウではInstrumentの親ビューポートの縦・横バーをAppKitで表示し、既存のスクロール位置と同期する。英語2×と日本語1×の720 pt窓で、各バーの矢印が位置を0→16→0 ptと移し、対応する入力欄のAX座標も元に戻ることを確認した。操作前後のProjectとDLPは全バイト一致した。日本語の座標比較には両言語で名称が共通するMSB欄を使った。共用部品を使う独立Bandでも狭い窓の矢印とスクロールを再試験した。[英語の操作と座標](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-viewport-rails-accepted.tJ5DZ0/live/viewport-en2/>) · [日本語の操作と座標](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-viewport-rails-accepted.tJ5DZ0/live/viewport-ja1-msb/>) · [Band回帰](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-viewport-rails-accepted.tJ5DZ0/live/band/>)

同候補でInstrumentのRoot・Sustain編集、履歴、別起動、白鍵と黒鍵の48 kHz試聴を再試験した。保存DLPは先行候補と全バイト一致した。[Instrument回帰](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-viewport-rails-accepted.tJ5DZ0/live/instrument-en2/>)

署名済みarm64実行ファイルのSHA-256は `d3df13be04c3fe1e96570424ca5d7fe8bb9d05da1668b494d22fa4b54f42bb44`、ZIPは `a8ea47d5acdd12b259a732d48fae5670207c6ffd9a059f45a2d0dc8630b99b53`。標準160件、比較159件のCTestが通過した。監査用再リンクで実行コードが一致し、`juce_graphics` 18、`juce_gui_basics` 5、描画専用143オブジェクトのJUCEヘッダー参照0件を照合した。候補268ファイルと検証資料228ファイルを照合してCT2000X8へ保管した。[候補と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-viewport-rails-accepted.tJ5DZ0/package/>) · [保管台帳](../../local/external-storage/juce-retirement-native-dls-viewport-rails-2026-12-06.tsv)

## 2026-12-06のDLS文書枠とInstrumentの操作部

独立DLSの埋め込みJUCE peerを外し、Instrument・Collection・Wave PoolをAppKitの文書枠へ直接載せた。InstrumentのDrums・操作ボタンとRegion Wave、Collectionの4つの選択欄と操作ボタンをAppKit入力へ接続した。最初の直接候補では読み取り用MSBラベルがAXに出なかったため、見えている範囲のラベルをAppKitで公開した。修正候補でMSB→LSB→Patch→Drums→Stop→Region Wave、Returnでの一覧、Esc後のフォーカス復帰を確認した。[独立DLSの初回試行](../../local/juce-retirement-dec01/appkit-direct-dls-proof.P1jRen/instrument/) · [Tabと一覧取消し](../../local/juce-retirement-dec01/appkit-direct-dls-ax-proof.ePi4zK/instrument/keys-en2/) · [AXの読み取りラベル](../../local/juce-retirement-dec01/appkit-direct-dls-ax-proof.ePi4zK/instrument/full-en2/before-root-undo.ax)

英語2×、日本語1×でRootとSustainの編集、取り消し、履歴、DetailsとEditからの画面切替、保存を照合した。日本語では描画の初回失敗と復旧、720 ptの両軸の矢印と背景ホイールも確認した。Regionの右クリックからPropertiesを開き、取消しと入力前後のファイル一致を確認した。日英の白鍵・黒鍵は48 kHzで再演奏し、Stop後のピークは0だった。保存DLPと48 kHz・16 bitステレオ96,000フレームの範囲WAVは先行候補と全バイト一致した。[英語のInstrument](../../local/juce-retirement-dec01/appkit-direct-dls-ax-proof.ePi4zK/instrument/full-en2/) · [日本語のInstrument](../../local/juce-retirement-dec01/appkit-direct-dls-ax-proof.ePi4zK/instrument/full-ja1/) · [親スクロール](../../local/juce-retirement-dec01/appkit-direct-dls-ax-proof.ePi4zK/instrument/viewport-ja1/) · [Regionメニュー](../../local/juce-retirement-dec01/appkit-direct-dls-ax-proof.ePi4zK/menu/menu-en2/) · [範囲WAV](../../local/juce-retirement-dec01/appkit-direct-dls-ax-proof.ePi4zK/range-wav.txt)

署名済みarm64実行ファイルSHA-256は `be3a1d0809be3bcb5ff6bf5fb7358b3d399fc95500717d0444c141b314a8fe36`、ZIPは `c99db96638f9c2a122d4c69b4d10545f09a5e50ee4257b1e41c3bc1bb47a51cc`。標準160件、比較159件のCTest、展開後の署名と監査用再リンクの実行コードを照合した。リンク入力は `juce_graphics` 18と `juce_gui_basics` 5、描画専用143オブジェクトからのJUCEヘッダー参照は0件だった。[候補・CTest・監査](../../local/juce-retirement-dec01/appkit-direct-dls-chord-palette-signed.8tYWFs/)
