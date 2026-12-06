# DLS Wave Poolと独立Wave文書の描画退役

2026-12-02（日本時間）。DLS Wave Poolの専用波形、PCM選択、ループ印とズームボタンをReskiaへ移した。独立WaveはReskiaの波形表示を標準にし、Wave Toolsの親画面、操作ボタンと状態をReskia、入力欄を子文書peer内のAppKitで提示する。Wave Toolsのコンテキストメニューは独立したウィンドウで波形より手前に開く。PCM編集、ループハンドル、横スクロールの座標と文書コマンドは既存の入口を使う。[DLS Wave Pool](../../apps/desktop/src/editors/DlsEditor.cpp) · [Wave文書とTools](../../apps/desktop/src/editors/WaveEditor.cpp) · [波形の描画](../../apps/desktop/src/sequence/WaveformPaint.cpp)

## 候補と素材

署名済みZIPを空の場所に展開したarm64実行ファイルのSHA-256は `afb7223d8b3e269341156cbb8d9ace7981971dd7b25001ae3dac18c861af0bf0`、ZIPは `3d0b396178bf1bf0d7578da96a00fa617ab7875cbe01f2bc450c9e56481e7e31`。標準ReleaseのCTest 160件と比較構成159件が通過した。先行候補は `1febfb40…`。`S3 Study.pro` 内のDLS Wave PoolのTone、Alternate 660と、独立 `Stereo.wvp` を別々の作業コピーで開いた。機器列挙を置き換える診断ライブラリを使わず、`--open`、`--ui-settings`、`--monitor-probe` から通常起動した。[候補とハッシュ](../../local/juce-retirement-dec01/dls-wave-surfaces-candidate.ENTKQZ/sha256) · [標準CTest](../../local/juce-retirement-dec01/dls-wave-surfaces-candidate.ENTKQZ/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/dls-wave-surfaces-candidate.ENTKQZ/compat-ctest.log) · [素材のハッシュ](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/materials.sha256)

受入証拠1,044ファイルと標準候補132ファイルをCT2000X8へ複製し、全ファイルのSHA-256と展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-wave-surfaces-2026-12-02.tsv)

標準バイナリでWave Pool、独立WaveとWave Toolsの直接描画経路を確認した。旧波形と旧親画面のJUCE描画シンボルおよび `PRODUCER_NATIVE_WAVEFORM` の試験切替は標準バイナリから外れた。波形描画ターゲットのコンパイル依存を照合し、JUCEヘッダーへの参照は0件だった。[バイナリの経路](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/final-routes.txt) · [波形描画のコンパイル依存](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/waveform-deps.txt)

## 入力と保存

Wave Poolでは800サンプルのToneから4,800サンプルのAlternate 660へ切り替え、ズーム、横スクロール、範囲選択、削除を照合した。Alternate 660のフレーム290から387の手前まで97フレームを削除した。独立RIFF検査で、残りのPCMとその他のチャンク、4,703フレームの保存結果を確認した。Undoして保存すると入力DLPに戻り、Redoと別起動で削除後の波形とフレーム数を確認した。[Wave Poolの再現手順](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/acceptance.py)

`Stereo.wvp` ではWave Toolsを右クリックから開き、Root keyからFine tuneへTabで移った。仮入力をEscで取り消し、+7 centsをReturnで確定した直後にページ一覧を開いてPCM Editへ切り替えた。一覧を開く操作のマウス解放と候補選択を区別し、一覧を開く際に入力欄からフォーカスを戻した。数値欄に戻るとCut・Copy・Deleteが無効になった。PCM音量を75%に設定し、独立RIFF検査で左右48,000フレームの全サンプルとFine tuneを照合した。保存WVPは先行候補と全バイト一致し、SHA-256は `8947d6ba1f613fad7c3ce0d4e66e25b1e12645af51e41dd390e6388efac91f9a` だった。[PCM EditのAX](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/shipped-stereo-en2/pcm-scaled.ax)

独立Waveのループ終端ハンドルをドラッグし、プレビュー、Esc後の保存ファイル、Undo／Redoを照合した。ループ開始1,000・長さ5,144フレームで、保存済みWVPは先行候補と全バイト一致した。SHA-256は `fd491a8d8a8d3bd5cb4dc7df49785eeb38298a55fb43d35926fac5aac5cd9b46` だった。[ループの保存値](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/shipped-loop/loop-result.json)

## 画面と試聴

英語1280 ptの2×では、先行候補とズーム、スクロール、両ページの値・状態と位置が一致した。横スクロールは同じ1ステップのAX操作で表示開始フレームを照合した。波形の細線・ループの点線・ズーム記号とAppKit入力の枠には画素差がある。両波形の診断PNGと対応する実画面では、波形と横バー・ズームボタンの比較範囲で最大RGB 1階調の差だった。[Wave Poolの画面比較](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/pool-en2-comparison.txt) · [独立Waveの画面比較](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/stereo-en2-comparison.txt) · [Poolの診断](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/final-pool-diagnostic.txt) · [独立Waveの診断](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/final-stereo-diagnostic.txt)

英語1280 ptと日本語900 ptの1×／2×で表示、ズーム、スクロール、選択とWave Toolsを照合した。Wave Pool、独立Wave、Wave Toolsの3面で初回作成を失敗させるとAppKitの状態表示が出た。倍率変更時の失敗では直前のReskiaフレームを保持し、2×へ戻した後に画面が復帰した。共用一覧の変更を同候補のDLS Collectionでも再試験した。[全条件の比較と復旧](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/final-verification.log) · [DLS Collectionの回帰](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/shipped-collection-regression.driver.log)

別プロセスで保存した `Stereo.wvp` を開き、Fine tuneとPCMを復元した。Wave ToolsのAuditionから48 kHzのCore Audio callbackでWaveの発音を確認し、Stop後のピークは0だった。Waveの読み込み欠落、ルーティング欠落、外部callback欠落、レンダー期限超過は0件だった。音響録音・聴取と物理ディスプレイ間の移動は最終統合試験へ引き継ぐ。[先行候補の試聴](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/reopened-prior-stereo-en2/audio.json) · [最終候補の試聴](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/shipped-reopened-stereo/audio.json)

Wave PoolのPlay From Startでは先行・最終候補ともに、別起動したAlternate 660の4,703フレームを48 kHzのCore Audio callbackで生成し、自然終了後のピークは0だった。保存済みS3 Projectから出力したtick 0〜3,072の範囲WAVは48 kHz・16 bitステレオの96,000フレームで、先行候補と全バイト一致した。WAVのSHA-256は `7a9c6c3c66517cd2a24e077373cb1495e37c65c7f8ad057aae1f7ccf6ba5b8cd` だった。[Wave Poolの試聴](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/pool-transport.log) · [範囲WAV](../../local/juce-retirement-dec01/dls-wave-surfaces-proof.yJLS74/shipped-export.driver.log)

## 次の比較基準

独立したWave Track文書とWave項目・Track Propertiesの残りを `Layer Study.pro` で照合する。Layer HostのWave Part 1を展開し、レイヤーbのChimeを開く。Part設定、PCMと時刻の入力、タブ、状態欄、配置先、保存と別起動を比較する。Wave Toolsのコンテキストメニューの描画は共通ポップアップの退役項目へつなぐ。[Wave Track文書の先行受入](macos-juce-retirement-wave-track-document-2026-11-30.md) · [後続素材のハッシュ](../../local/juce-retirement-dec01/wave-track-surfaces-proof.qUeINN/materials.sha256)

## 2026-12-06の独立DLS Wave PoolのPCM入力

独立DLS Wave Poolの波形へのポインター入力をAppKitへ移した。英語2×、日本語1×、共有方式でAlternate 660の290〜386番目の97フレームを削除し、4,703フレームになったPCMと他チャンクを独立RIFF検査で確認した。保存DLPは先行候補と全バイト一致して `6ff265e7c1de916048ec422d3035bc98bba5c102e0c2bf8da1e0a2b3e443a4e6` になった。Undo保存で入力ファイルへ戻り、Redo後の別起動で削除結果を復元した。英語2×の波形2領域は6状態で全画素一致した。範囲選択とRedoの右矢印にはRGB最大8階調の差があった。[独立RIFF検査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-pointer-accepted.25bRzk/live/pool/pcm-riff.log>) · [画素比較](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-pointer-accepted.25bRzk/live/pool/pixels-en2.log>) · [別起動](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-pointer-accepted.25bRzk/live/pool/native-reopen/>)

署名済みarm64実行ファイルのSHA-256は `b6e9e6c7ef1a8a7ea807d5ea93e038840be164e31c98c5ce0ef1199568aa36b5`、ZIPは `244a368759b72d2c80c621bbdce44edb04ee8868611282db4239366c37c8f69d`。標準160件、比較159件のCTestと展開後の署名、再リンクした実行コードの一致を確認した。候補269ファイルと検証資料1,079ファイルを照合してCT2000X8に保管した。[候補と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-pointer-accepted.25bRzk/package/>) · [保管台帳](../../local/external-storage/juce-retirement-native-dls-wave-pointer-2026-12-06.tsv)

## 2026-12-06の独立DLS Wave Poolのズームと横スクロール

独立Wave Poolの倍率ボタンと横バーをAppKitへ移した。英語2×と日本語1×でTab、Shift＋Tab、Return、左右キーと矢印を照合した。既存の倍率1:4では左右キーが4フレーム、1:2では矢印が2フレームだけ移動し、逆方向で元に戻った。英語のToneでは横バーと矢印が無効だった。共有方式も同じ1ステップで位置とPCM保存を照合した。日英で削除・Undo／Redo、別起動と先行一致のDLPを確認した。[英語の操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-controls-accepted.Qedqls/live/pool/rail-en2/>) · [日本語の操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-controls-accepted.Qedqls/live/pool/rail-ja1/>) · [PCMの独立RIFF検査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-controls-accepted.Qedqls/live/pool/pcm-riff.log>)

英語の波形上下と横バーの矢印は6状態で先行候補と全画素一致した。ズーム入力へAppKitフォーカスが残る状態では、拡大ボタンに最大RGB 80階調の差があった。ビューポートの共用経路は独立BandとDLS Instrumentの狭い幅で再試験し、SequenceとMuteでは共有・独立の両方式で上下矢印の描画と位置の復元を照合した。[画素比較](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-controls-accepted.Qedqls/live/pool/pixels-en2.log>) · [DLSの回帰](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-controls-accepted.Qedqls/live/viewport/>) · [Bandの回帰](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-controls-accepted.Qedqls/live/band/>) · [SequenceとMute](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-controls-accepted.Qedqls/live/sequence/rail-pixels-short.txt>)

署名済みarm64実行ファイルのSHA-256は `4e556fcb08174ad9a80fec32cabefc2a1fb0efa9761ef37a14aac218f9851141`、ZIPは `65563b7c4aaadd01c043d6d1f6309f29b96a938132cc70b2b58ef4b5086524f4`。標準160件、比較159件のCTest、展開後の署名と再リンクしたコードの一致を確認した。候補268ファイルと検証資料626ファイルを照合してCT2000X8に保管した。[候補と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-controls-accepted.Qedqls/package/>) · [保管台帳](../../local/external-storage/juce-retirement-native-dls-wave-controls-2026-12-06.tsv)

## 2026-12-06の独立Wave文書の波形入力

独立Wave文書の波形でAppKitが範囲選択、ループ境界のドラッグ、右クリックとShift＋F10を受けるようにした。英語2×で録ったループの操作列では、ドラッグ中のプレビュー、Escでの取消し、確定、Undo／Redoを照合した。独立方式、共有方式、先行候補でループ開始1,000フレーム、長さ5,144フレームになり、保存WVPは全バイト一致した。SHA-256は `fd491a8d8a8d3bd5cb4dc7df49785eeb38298a55fb43d35926fac5aac5cd9b46`。Shift＋F10でWave Toolsを開く前に、波形のAXフォーカスを確認した。メニューをEscで閉じた後も入力ファイルは同じだった。[操作と保存](../../local/juce-retirement-dec01/appkit-native-standalone-wave-pointer-proof.JmCO8t/loop-native-en2/) · [キーとフォーカス](../../local/juce-retirement-dec01/appkit-native-standalone-wave-pointer-proof.JmCO8t/native-keys-verified-en2/)

Wave ToolsでFine tuneを7 cents、PCMの音量を75%に変更したWVPは先行候補と同じ `8947d6ba1f613fad7c3ce0d4e66e25b1e12645af51e41dd390e6388efac91f9a` だった。編集ファイルを別プロセスで開いて48 kHzのCore Audio callbackで試聴し、Stop後の最終ブロックのピーク0と欠落0件を確認した。日本語900 pt・1×では波形と操作面を同時に初回失敗させ、AppKitの状態表示と再描画後の復旧を確認した。[別起動と試聴](../../local/juce-retirement-dec01/appkit-native-standalone-wave-pointer-proof.JmCO8t/audio-reopen-en2/audio.json) · [日本語の復旧](../../local/juce-retirement-dec01/appkit-native-standalone-wave-pointer-proof.JmCO8t/narrow-native-ja1/)

署名済みarm64実行ファイルのSHA-256は `abae5d96a8d700897825316681027a919eeaa51b64502d6beb198a6ec1c10acf`、ZIPは `b0677324bf83cb55b3c83c26cda724eb594f9a27d86f6ec3f7538e465e78e2f8`。標準160件、比較159件のCTest、展開後の署名、再リンクしたコードの一致を確認した。候補268ファイルと検証資料230ファイルをCT2000X8へ保管した。[候補と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-standalone-wave-pointer-accepted.6BHYyO/package/>) · [保管台帳](../../local/external-storage/juce-retirement-native-standalone-wave-pointer-2026-12-06.tsv)

## 2026-12-06の独立Wave文書の操作部

独立Wave文書の横スクロール、ズーム、操作ボタン、Wave Toolsの欄をAppKitへ接続した。横バーをTabで選択し、Home／Endと左右キー、矢印を照合した。英語2×では1ステップ1,750フレーム、日本語1×では1,142フレームで、左キーと左矢印で0へ戻った。共有方式、TabとEsc、Wave Tools、PCM編集、ループの履歴、保存WVPと別起動の48 kHz試聴・Stopを照合した。初回失敗時の状態表示と倍率変更時に保持した画面からの復旧を確認した。[日英のバー](../../local/juce-retirement-dec01/appkit-native-standalone-wave-controls-proof.LKIMuI/rail-en2/rail.json) · [日本語1×](../../local/juce-retirement-dec01/appkit-native-standalone-wave-controls-proof.LKIMuI/rail-ja1-pass/rail.json) · [画面の復旧](../../local/juce-retirement-dec01/appkit-native-standalone-wave-controls-proof.LKIMuI/resize-en2/)

英語2×の同じ波形位置では6状態の上下2領域が先行候補と全画素一致した。スクロール直後の画像は、先行の右矢印操作が押下中に3ステップ、新候補が1ステップ進んだため表示位置が異なる。Wave Toolsで拡大ボタンのフォーカスと矢印のホバーに画素差があった。ループとPCMの保存WVPは先行候補と全バイト一致した。[画素とAXの照合](../../local/juce-retirement-dec01/appkit-native-standalone-wave-controls-proof.LKIMuI/pixels-en2.log) · [PCMの別起動](../../local/juce-retirement-dec01/appkit-native-standalone-wave-controls-proof.LKIMuI/audio-reopen-en2/audio.json)

署名済みarm64実行ファイルのSHA-256は `008f36e5ca4bea50ca19739ef218ba2c1a072f5cb8f44ae005909e06d04f89fe`、ZIPは `dbd646dd71fd887831176aff8d301fd82f6707c781b5c2b97c6592cd63102487`。標準160件、比較159件のCTest、展開後の署名、再リンクしたコードの一致を確認した。候補268ファイルと検証資料347ファイルをCT2000X8へ保管した。[候補と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-standalone-wave-controls-accepted.62wOrr/package/>) · [保管台帳](../../local/external-storage/juce-retirement-native-standalone-wave-controls-2026-12-06.tsv)

## 2026-12-06の独立Wave文書の直接AppKit表示

単独の `Stereo.wvp` を開くと、独立文書方式で埋め込みJUCE peerを置かずに、波形、Wave Tools、AppKitの入力欄と横スクロールを表示する。先行候補 `ce5f8eaa…` では、起動時の最大化に横バーが追従せず、英語2×の左矢印は波形の左端から3 pt、ズームボタンから下に29 ptずれた。文書が同じAppKitビューを再利用しても横バーを新しい枠に配置するよう変更した。日英とも起動直後、ループ境界のドラッグ中、Escでの取消し、確定、Redo後の5状態で横バーとズームボタンが同じ高さになった。保存したループは開始1,000、長さ5,144フレームで先行のWVPと全バイト一致した。[修正前の配置](../../local/juce-retirement-dec01/appkit-direct-standalone-wave-proof.kegVal/loop-native-en2/wave-stereo.ax) · [日英の配置と保存](../../local/juce-retirement-dec01/appkit-direct-standalone-wave-alignment-proof.7ZnQ4Q/startup-alignment.log)

英語2×と日本語1×の独立方式、英語2×の共有方式で文書ホストを確認した。独立方式の波形・バーの矢印・ズームは、英語2×で先行と同じ7状態を比較して全画素一致した。欄とページのフォーカス表示に画素差があった。Tab、Shift＋F10、先行一致のFine tuneとPCM編集、波形と操作面の初回失敗からの復旧を照合した。別起動で編集済みPCMを48 kHzのCore Audioで試聴し、Stop後の最終ブロックのピーク0と欠落0件を確認した。保存パネルから書き出したWAVの形式と192,000バイトのPCMは入力WVPと一致した。[画素](../../local/juce-retirement-dec01/appkit-direct-standalone-wave-alignment-proof.7ZnQ4Q/pixels-en2.log) · [再生とStop](../../local/juce-retirement-dec01/appkit-direct-standalone-wave-alignment-proof.7ZnQ4Q/audio-reopen-en2/audio.json) · [PCM書き出し](../../local/juce-retirement-dec01/appkit-direct-standalone-wave-alignment-proof.7ZnQ4Q/export-save-native-en2/pcm-export.log)

StreamingシートはEscで閉じるとStreamingボタンへフォーカスを戻す。0.25秒の先読み、Streaming、Load on demandを確定した。先行・共有方式を含む3つの保存WVPは全バイト一致し、別起動で各設定を復元した。独立RIFF検査では `wavh` の値とフラグを読み、他チャンクが入力と一致した。[シートの操作と復元](../../local/juce-retirement-dec01/appkit-direct-standalone-wave-alignment-proof.7ZnQ4Q/sheet-native-en2-reopen/) · [独立RIFF検査](../../local/juce-retirement-dec01/appkit-direct-standalone-wave-alignment-proof.7ZnQ4Q/riff-validation.log)

署名済みarm64実行ファイルのSHA-256は `83e34314cc1c82ed8ff1776ecf6f8d20d29668af0ce231d7b5fc472983425ab1`、ZIPは `289dc49e21475a19152cb0e2381b1c33a2ac602f11bc336ce14c31598f311046`。標準160件、比較159件のCTest、展開後の署名、再リンクしたコードの一致を確認した。候補268ファイルと検証資料399ファイルをCT2000X8へ保管した。[候補と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-standalone-wave-alignment-accepted.uCgPKb/package/>) · [保管台帳](../../local/external-storage/juce-retirement-direct-standalone-wave-alignment-2026-12-06.tsv)
