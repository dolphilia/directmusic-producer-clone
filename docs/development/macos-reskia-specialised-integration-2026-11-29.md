# 展開候補でのWave・DLS専用PropertiesとSegmentダイアログの統合受入

前回と同じarm64展開候補 `701168a749650ace75e47f9af02add4921ac7c811393e95685ee75422367b069` を使い、署名と実行ファイルのハッシュを再照合した。両Release構成のCTest各159件、描画面の強制失敗・復帰は同じ候補の先行結果を引き継ぐ。証拠のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-specialised-integration.ZKRqW6/`。AppKit窓を共通とし、Controls、Editors、AppKit Reskia Frameの切替をJUCE比較で0、Reskiaで1にした。候補のソースと検証条件は先行記録にある。[前回の統合試験](macos-reskia-properties-integration-2026-11-29.md) · [同じ候補の構築と復帰試験](macos-reskia-timeline-paint-cost-2026-11-29.md)

## Wave項目のタブ・範囲ロック・減衰

`local/evidence/gui05c-wave-track/input/` の `Layer Study.pro` を別々に複製し、日本語1280 ptで開いた。Wave Part 1を展開してChimeを選び、F11でウェーブのプロパティを表示した。EndロックをオンにするとEnd Secのスピンが無効になり、同じEV2785上の2倍と等倍でタブ・ロック・入力のAX矩形が一致した。ロックを解除してLoop、Variation、Performanceを開いた。Performanceの減衰レールの比較領域は両倍率で全画素一致した。ロックの比較では等倍440画素中96画素、2倍1760画素中201画素に色差があり、矩形と入力への反応は一致した。[Waveの専用タブとスライダー](../../apps/desktop/src/editors/WaveEditor.cpp#L68) · [範囲ロック](../../apps/desktop/src/editors/WaveEditor.cpp#L965)

等倍で減衰スライダーをドラッグし、`-6.15 dB` をApply Placementで確定した。Undoで `0.00 dB`、Redoで `-6.15 dB` を復元した。保存して2倍に戻し、別プロセスで同じPerformanceを開いて値を再確認した。空きLayerからウェーブトラックのプロパティも開いた。ログで専用タブ、範囲ロック、スライダー、項目とトラックの背景のReskiaからAppKitへの出力を確認した。画面、AX、素材ハッシュは `verified-wave-{direct,legacy}/{edit,reopened}/`、手順は `entry.zsh` と `wave-actions.zsh`、画素集計は `pixels/wave-*.json`。

入力 `Layer Host.sgp` のSHA-256は `0b8a28bbb10f068f291474a7e3b2ac7e7fef917436058450aa05e982136cbbbf`。保存後は両方式で `65a3e87630c2782cc57fb68c3a6ef8075ca529da1b5c5dac0f612f832625bb16` となり、個別受入の保存結果と全バイト一致した。RIFF独立比較では当該Waveの `waih` の音量だけが0から-615に変わった。Projectと他の資産のハッシュを保持した。結果は `wave-riff.json`。[Waveの個別受入](macos-reskia-specialised-properties-2026-11-29.md#wave項目の実機比較)

## DLSリージョンの減衰

日本語900 ptで `BandProject.pro` を開き、`Mac Tone.dlp` のInstrument 1のC4〜C7リージョンをダブルクリックしてエディターを前面にしてからF11を押した。減衰のOverrideをオン、等倍で `15.39 dB` に設定した。UndoでOverrideが外れ、`0.00 dB` のスライダーが無効になった。Redoで上書きと値を復元し、DLSエディターが前面にあることを確認して保存した。2倍に戻して別プロセスを起動し、同じリージョンで結果を照合した。2倍と等倍のAX値・矩形は一致した。減衰レールと無効な微調整レールの比較領域では、撮影状態に応じて全画素一致か最大RGB差1だった。ログにDLSの専用スライダーのAppKitバッキングへの描画を確認した。証拠は `verified-dls-{legacy,direct}/{edit,reopened}/`、`pixels/dls-*.json`、`dls-actions.zsh`。[DLS専用スライダー](../../apps/desktop/src/editors/ProducerProperties.cpp#L3098)

`Mac Tone.dlp` の入力SHA-256は `988c7a59af8f97f9bb17b62eca93d54e75121affd159d59c576ad6b3fadf6001`、両方式の保存後は `0c7141b29cd69dfe75bb1692eb41a11c935f3bf93691b3ea6bb2351139ff89e1`。独立RIFF比較でC4〜C7の `wsmp` の減衰のみ0→10085990に変わった。ほかの子文書のハッシュは一致した。結果は `dls-riff.json`。[DLSの個別受入](macos-reskia-specialised-properties-2026-11-29.md#dlsリージョンの実機比較)

## WaveとDLSの音声

編集後の別コピーから0〜6144 tickの48 kHzステレオ16ビットWAVを書き出した。Wave、DLSとも192000フレームで、両方式と個別受入時の結果がそれぞれ全バイト一致した。SHA-256はWaveが `803956797c2a1f0ac8940bed1f6c0d6158b6adf3f4af974044ff45c47b96bd5c`、DLSが `230a6a6243bb5404fc492fb162849668e935a08e1b59f358225a37aa91ab3f35`。

Core Audioの実機診断を別に実施し、MacBook Proのスピーカーを48 kHzで開いた。1回目と再演奏でWaveとDLSそれぞれのフレームを確認した。ピークはWaveが0.101491、DLSが0.168778で両描画方式が一致し、停止後は各0だった。Waveの累積フレームはReskia 56320、JUCE 57344で、DLSは両方式とも45344だった。証拠は `audio/`、`audio.zsh` と `wave-dls-audio.sha256`。

## Segment Lengthと単独の境界Properties

`Start Length Proof.pro` を日本語900 ptで開き、Segment1の「セグメント」タブからSegment Lengthを表示した。2倍から等倍へ切り替えて値と操作領域を照合した。Clocktimeを選ぶと時刻欄が有効になり、表示は1分22秒になった。Cancelで21小節を維持し、再度開いて上スピンで22小節を確定した。Undo／Redoで21／22を往復した。

Segmentエディターを閉じ、TreeのSegment1から単独の境界Propertiesを開いた。Valid Startの「任意の位置」が無効であることと、「準備時間の後」の押下・解放を確認した。Undoで「すぐに応答」、Redoで「準備時間の後」に戻した。Save Projectで保存し、2倍へ戻した。別プロセスで22小節と「準備時間の後」を復元した。Reskiaの通常ログでLengthのラジオ、境界のグループ枠・ラジオのAppKitバッキングへの描画を確認した。ラジオの矩形・選択値は両方式で一致し、円の比較領域には等倍で最大44のRGB差があった。

保存した `Segment1.sgp` のSHA-256は両方式とも `995921a70a600a52ccad839447c88401b1d3847ce6a690ee30dce2594de255e0` で、先行の個別受入と一致した。RIFF独立比較で `segh.mtLength` が64512→67584 tick、`dwResolution` が `0x20`→`0x420` に変わり、開始は3072 tickを維持した。証拠は `verified-segment-{direct,legacy}/{edit,reopened}/`、`segment-riff.json`、`pixels/segment-*.json`、手順は `segment-actions.zsh`。[初回のLength・境界比較](macos-reskia-specialised-properties-2026-11-29.md#segment-lengthとboundaryの実機比較)

編集したコピーの3072〜6144 tickの範囲WAVは両方式と先行試験で全バイト一致した。SHA-256は `fecfba923b4750cbfc5f18eb95de9bbd1f6d3dd7b1153b8d6dfba0502e202f31`。内蔵出力48 kHzのCore Audio診断で初回の非無音28157フレーム、ピーク0.0366204、停止後のピーク0を両方式で照合した。結果は `audio/segment-*/` と `segment-audio.sha256`。

## 新規ファイルとトラックの複数追加

`Start Length Proof.pro` の未編集コピーを日本語900 pt・2倍で開いた。Command＋Nで一覧を開いて矢印で項目を変更し、「既定の名前を使用」を解除すると、空欄の間はOKが無効だった。`RasterReview` の入力でOKが有効になり、キャンセル後は入力全ファイルのハッシュを維持した。

Command＋Shift＋Tの「トラックを追加」でShift＋下矢印を押し、BandとChordを選んだ。Escで取り消すと4トラックのままだった。開き直して同じ選択を確定すると6トラック、Undoで4、Redoと別起動で6に戻った。両方式で保存した `Segment1.sgp` のSHA-256は `c561e1a4f8914c8d9c44eaa6110b35bbd62bc31f3f466d8704c306e436084edc`。RIFF比較ではBand（`DMBT`）とChord（`cord`）の追加のみを確認した。追加後の3072〜6144 tickの範囲WAVは、両方式と既存の同区間のWAVで全バイト一致した。内蔵出力48 kHzで発音・停止・再演奏を確認し、ピーク0.0366204と停止後0を両方式で観測した。

Reskiaの通常ログで新規ファイル行、トラック候補行、一覧枠・フォーカス、名前入力のAppKitバッキングへの描画を確認した。証拠は `choices-segment-{legacy,direct}/{edit,reopened}/`、`choices-riff.json`、`choices-audio/` と `choices-actions.zsh`。[新規ファイルとトラック追加の個別受入](macos-reskia-dialog-choices-2026-11-29.md#新規ファイルとトラック追加)

## 候補全体で確認した通常経路

先行17実行に、Wave・DLS・Segment Lengthと境界・新規ファイルとトラック追加の編集と別起動の8実行を加えた。同じ候補の通常25実行で119の描画名を識別し、この範囲でログに現れた暗黙のJUCE描画・合成と分類できないログ行は0件だった。操作ごとのログ、描画名と実際の出力先は `covered-routes.json` に記録した。倍率往復は同じEV2785上で実行した。異なる倍率の物理ディスプレイ間の移動と、未照合のアプリ所有面の統合試験を引き継ぐ。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

## 2026-12-02のDLSリージョンのスライダー退役

浮動Propertiesのリージョンタブでは `DlsRegionSlider` が既存のSliderからレールの座標、値、無効状態を受け取り、レールとつまみをReskiaで直接描いてAppKitビューに提示する。値の変更通知とAXは従来のホストが仲介する。DLSプール内のWaveとWave文書には別のスライダー経路がある。[DLSリージョンの実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

署名済みarm64 ZIPのSHA-256は `f16e686d3502af97f2009fc9868829ed925516fc096850944198dbbbffe0acc3`、新規展開した実行ファイルは `79bd570b1dc461c7f39048ba3bc43a12f71b15e3a56a942bd34bc2aed0138fc4`。標準160件と比較159件のCTestが通過した。[候補](../../local/juce-retirement-dec01/dls-region-sliders.xyaP3a/sha256) · [標準CTest](../../local/juce-retirement-dec01/dls-region-sliders.xyaP3a/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/dls-region-sliders.xyaP3a/compat-ctest.log)

日本語900 ptの `BandProject.pro` で `Mac Tone.dlp` のInstrument 1・C4〜C7を開き、F11のリージョンタブで減衰の上書きを有効にして15.39 dBを選んだ。Fine Tuneは無効の0.00を維持した。減衰のUndo／Redo、保存と別起動、1×と2×のAX値と矩形を確認した。両スライダーの比較領域は1×／2×とも先行候補と全画素一致した。`--snapshot-properties` の診断PNGにも両スライダーが含まれる。`PRODUCER_DLS_REGION_SLIDER_SURFACE_FAILURE` の `initial` で状態表示、`resize` で直前フレーム保持を各スライダーで確認した。通常と両障害試行の保存DLPは先行候補と全バイト一致し、SHA-256は `0c7141b29cd69dfe75bb1692eb41a11c935f3bf93691b3ea6bb2351139ff89e1`。[診断PNG](../../local/juce-retirement-dec01/dls-region-sliders.xyaP3a/verified-dls-direct/edit/appkit.png) · [1×の画素比較](../../local/juce-retirement-dec01/dls-region-sliders.xyaP3a/attenuation-pixels.txt) · [2×の画素比較](../../local/juce-retirement-dec01/dls-region-sliders.xyaP3a/redone-2x-pixels.txt) · [操作と再起動](../../local/juce-retirement-dec01/dls-region-sliders.xyaP3a/verified-dls-direct/) · [初回失敗](../../local/juce-retirement-dec01/dls-region-sliders.xyaP3a/fault-initial-dls-direct/edit/runtime.log) · [倍率変更失敗](../../local/juce-retirement-dec01/dls-region-sliders.xyaP3a/fault-resize-dls-direct/edit/runtime.log)

同じ保存素材の0〜6144 tickのWAVが先行と全バイト一致した。SHA-256は `230a6a6243bb5404fc492fb162849668e935a08e1b59f358225a37aa91ab3f35`。Core Audioの48 kHz実機ではDLS発音、ピーク0.168778、停止後0と再演奏後の停止を確認した。[範囲WAVとCore Audio](../../local/juce-retirement-dec01/dls-region-sliders.xyaP3a/audio/)

別の作業コピーでFine Tuneの上書きを有効にし、先行候補 `bd3b8494…` とこの候補で同じ位置から43.05を選んだ。Undoで無効な0.00に戻り、Redoと別起動後は43.05を復元した。両候補のDLPは全バイト一致し、SHA-256は `344ada773746bc627dd4d5c2b54cd4ed291a94710395426e97626ba38a623cb4`。[先行操作](../../local/juce-retirement-dec01/dls-region-sliders.xyaP3a/fine-old-dls-direct/) · [標準候補と別起動](../../local/juce-retirement-dec01/dls-region-sliders.xyaP3a/fine-native-dls-direct/)

## 2026-12-02のWave項目の減衰と範囲ロック退役

Wave項目のPerformanceとWave Track／Partの減衰スライダーを、DLSリージョンと共用する `PropertySlider` へ接続した。既存のSliderからレールの座標、値、フォーカスを受け取り、Reskiaが図形を専用AppKitビューへ提示する。項目のEnd／LengthとLoop LengthのロックはReskiaの矩形と同梱SVGを使う。従来のボタンとSliderが入力・AXを仲介する。標準構成の旧描画は外し、従来の経路は比較構成で使う。[スライダーとロックの実装](../../apps/desktop/src/editors/WaveEditor.cpp) · [共用スライダー](../../apps/desktop/src/appearance/PropertySlider.h)

標準160件と比較159件のCTestが通過した署名済み候補 `ee83327f…` を新規展開した。日本語900 ptの `Layer Study.pro` でChimeを選択してF11を開き、EndロックでEnd Secのスピンが無効になることを確認した。1×／2×の比較領域では減衰レールとつまみが全画素一致し、EndロックのSVG輪郭は1×で49画素、2×で106画素に差があった。OS窓とクリック位置が重なる環境で、ウィンドウを900 ptにして操作を再現した。`--snapshot-properties` からWaveの専用Propertiesの内容も採取した。[候補](../../local/juce-retirement-dec01/vst3-appkit-candidate.IggwHe/sha256) · [ロックの診断PNG](../../local/juce-retirement-dec01/wave-performance-locks.e78Kbq/narrow-wave-direct/edit/appkit.png) · [減衰の画素比較](../../local/juce-retirement-dec01/wave-performance-locks.e78Kbq/performance-2x-pixels.txt) · [ロックの画素比較](../../local/juce-retirement-dec01/wave-performance-locks.e78Kbq/locked-2x-pixels.txt)

減衰をドラッグし、Apply Placementで−6.15 dBを確定した。Undoで0.00、Redoと別起動で−6.15を復元し、Wave Partタブの減衰欄も表示した。2種類のサーフェス強制失敗を個別に記録し、初回はAppKit状態表示、倍率変更時は直前のReskiaフレームを保持した。通常と両障害試行の保存SGPは先行と全バイト一致し、SHA-256は `65a3e87630c2782cc57fb68c3a6ef8075ca529da1b5c5dac0f612f832625bb16`。48 kHzのCore AudioでWave発音、ピーク0.101491、停止と再演奏後の停止を確認した。0〜6144 tickのWAVも先行と全バイト一致し、SHA-256は `803956797c2a1f0ac8940bed1f6c0d6158b6adf3f4af974044ff45c47b96bd5c`。[編集と別起動](../../local/juce-retirement-dec01/wave-performance-locks.e78Kbq/narrow-wave-direct/) · [初回失敗](../../local/juce-retirement-dec01/wave-performance-locks.e78Kbq/narrow-initial-wave-direct/edit/runtime.log) · [倍率変更失敗](../../local/juce-retirement-dec01/wave-performance-locks.e78Kbq/narrow-resize-wave-direct/edit/runtime.log) · [Core AudioとWAV](../../local/juce-retirement-dec01/wave-performance-locks.e78Kbq/audio/)

同じ候補のPerformanceを診断PNGに採取した。Lengthのロックを外すとLength Secのスピンが有効になり、再ロックで無効に戻った。Loop LengthのロックはLoopがオフの間は無効で、Loopを有効にしてロックするとLoop Length Secが無効になった。[Performanceの診断PNG](../../local/juce-retirement-dec01/wave-performance-locks.e78Kbq/more-locks-wave-direct/edit/appkit.png) · [LengthとLoop Lengthの操作](../../local/juce-retirement-dec01/wave-performance-locks.e78Kbq/more-locks-wave-direct/edit/)

共用化後の同じ候補でDLSリージョンの減衰15.39 dB、Fine Tuneの無効、診断PNG、保存と別起動を再試験した。保存DLPは共用化前と全バイト一致した。[DLSリージョンの回帰試験](../../local/juce-retirement-dec01/dls-region-sliders.xyaP3a/shared-regression-dls-direct/)

## 2026-12-02のDLSとWaveのSampleスライダー退役

DLSプールと独立WaveのSampleで、減衰とFine Tuneを `PropertySlider` からAppKitへ提示する。入力とAXを受け持つホストが座標と状態を渡し、レール・つまみ・フォーカスとWave項目の範囲ロックをJUCEに依存しない `PropertyFrame` がReskiaで描く。標準のDLS用Sliderの `drawLinearSlider` 実装を削除し、比較構成で従来の描画を保持した。[共用描画](../../apps/desktop/src/appearance/PropertyFrame.cpp) · [Sampleのホスト](../../apps/desktop/src/editors/ProducerProperties.cpp) · [コンパイル依存](../../local/juce-retirement-dec01/wave-sample-sliders.FGyD82/paint-deps.txt)

候補のarm64 ZIPは `04905cb30b6b1a03a0c714f98035310f86c43d89ebf458808711218062fd4ab9`、新規展開した実行ファイルは `f6512c896728b1540cdeefa47247ca2c5dc696674f51ab3622ba0d12f1b309d1`。署名を検証し、標準160件と比較159件のCTestが通過した。[候補とハッシュ](../../local/juce-retirement-dec01/wave-sample-sliders.FGyD82/sha256) · [標準CTest](../../local/juce-retirement-dec01/wave-sample-sliders.FGyD82/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/wave-sample-sliders.FGyD82/compat-ctest.log)

日本語900 ptの `BandProject.pro` で、`Mac Tone.dlp` のウェーブにある `Tone` と、独立文書 `Stereo.wvp` をそれぞれ開きF11でSampleを表示した。両方で減衰を17.1 dB、Fine Tuneを9.86半音にし、Undoを2回、Redoを2回、保存と別起動を照合した。1×／2×の未編集と編集後に比較した両スライダー領域は、先行候補 `ee83327f…` と全画素一致した。`--snapshot-properties` で診断PNGを採取した。`PRODUCER_WAVE_SAMPLE_SLIDER_SURFACE_FAILURE` の `initial` と `resize` を両入口で試し、AppKitの状態表示、前フレーム保持、復旧後の編集と保存を確認した。[DLSの操作と診断](../../local/juce-retirement-dec01/wave-sample-sliders.FGyD82/sample-native-pool-dls-direct/) · [Waveの操作と診断](../../local/juce-retirement-dec01/wave-sample-sliders.FGyD82/sample-native-standalone-dls-direct/) · [画素比較](../../local/juce-retirement-dec01/wave-sample-sliders.FGyD82/pool-sample-2x-pixels.txt)

通常と両障害試行で、保存DLPのSHA-256は `ea5f92ee36b120ce888d5a33c4e201e5cd7b57d7f32c7811ebbbdcf459e7211d`、保存WVPは `4f3d5ebe528a48d12ddfab8091ed30c3b007ef3f233c4cec589fb1ae1a4b8b5b` となり、先行候補と全バイト一致した。独立したRIFF検査で、両素材の変更は対象Waveの `wsmp` の値986と11206656だけだった。[DLPの独立検査](../../local/juce-retirement-dec01/wave-sample-sliders.FGyD82/pool-riff.json) · [WVPの独立検査](../../local/juce-retirement-dec01/wave-sample-sliders.FGyD82/standalone-riff.json)

48 kHzのCore Audioでは、DLS保存Projectの再生でDLS発音とピーク0.168778、独立Waveの試聴でWave発音とピーク0.157770を確認した。再演奏と両方の停止後0も照合した。0〜6144 tickのProject書き出しは両候補、両編集コピーで全バイト一致し、SHA-256は `c5e7eaac2ae55b81d7aece240840a638b8c3160f48a1385f40192b651a72b100`。この範囲の比較では、二つのSample編集後のミックスも同じだった。[書き出しと実機試験](../../local/juce-retirement-dec01/wave-sample-sliders.FGyD82/audio/)

## 2026-12-02のDLSとWaveのSample数値欄退役

標準の `DlsWavePanel` でTextEditorの表示とスピンボタン自身の描画を外した。共用 `PropertyNumberInput` が文字・選択とフォーカスをAppKitに提示し、ベベル・押下・無効は `PropertyFrame` の直接Reskia描画を使う。既存ホストからスピンの座標・クリックとAX、入力値の検証と文書編集を引き継いだ。独立WaveのLoop StartとLoop Endだけはフォーカスを離れたときにも確定する。Root Noteは数値と音名を受け付ける。[Sampleのホスト](../../apps/desktop/src/editors/ProducerProperties.cpp) · [AppKitの入力](../../apps/desktop/src/appearance/PropertyNumberInput_mac.mm) · [コンパイル依存](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/paint-deps.txt)

署名済みarm64 ZIPのSHA-256は `f5421cce392448d163182488bb2f389c28f749bb03acac14d7b4f0d0281546db`。空の場所に展開した実行ファイルは `ead2b4709a6968f99b63cfd1c7c654211124498d6424883b98503f207c275338`。標準160件と比較構成159件のCTestが通過した。先行候補はSampleスライダーを移した `f6512c89…`。[候補のハッシュ](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/sha256) · [標準CTest](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/compat-ctest.log)

日本語900 ptの `BandProject.pro` で `Mac Tone.dlp` のToneと独立文書 `Stereo.wvp` をそれぞれF11で開いた。入力と画面・キーからの増減で両方を−3.1 dB、7.25半音、Root Note C♯5にした。TabでFine Tuneの入力を確定しないことと、Escからの復帰を確認した。独立WaveのLoop StartはTabで確定しLoop Endへ移った。Shift+TabでLoop Startに戻った。独立WaveではLoop Lengthを3301に固定して1325〜4625へ移し、選択長80を固定して321〜400へ移した。両方のループ編集でUndo／Redoと保存・別起動を照合した。[入力素材のハッシュ](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/native-pool-dls-direct/edit/input.sha256) · [起動設定](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/materials/dls.settings) · [DLSの操作と別起動](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/native-pool-dls-direct/) · [Waveの操作と別起動](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/native-standalone-dls-direct/)

入力欄は先行の枠の1 pt内側に置いた。未編集時の入力欄とスピンの合計では、1×でToneの8,120画素中1,987、Stereoの11,756画素中2,827に差があった。2×はそれぞれ32,480画素中7,210、47,024画素中10,328だった。文字、ベベルと矢印に差がある。`--snapshot-properties` で両入口の診断PNGを採取した。`PRODUCER_WAVE_SAMPLE_NUMBER_SURFACE_FAILURE` でToneの初回にAppKitの状態表示、Stereoの倍率変更時に直前のフレーム保持を記録し、復旧した画面でループをオフにした後、無効化とUndoによる復元を確認した。[画素比較](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/pixels.log) · [Toneの診断PNG](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/native-pool-dls-direct/edit/appkit.png) · [Stereoの診断PNG](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/native-standalone-dls-direct/edit/appkit.png) · [初回失敗](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/fault-initial-pool-dls-direct/render/runtime.log) · [倍率変更失敗](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/fault-resize-standalone-dls-direct/render/runtime.log)

保存DLPのSHA-256は `5c16fb2d48df974e6a90c45f308eafcb3e8ffd979f75f8297d12d50ca84295cf`、保存WVPは `c27732e7236f05b67bafc0b735b8a70b8c5cfd280e73ed684db6665397b04dda`。両方とも先行候補の同じ操作結果と全バイト一致した。独立RIFF検査で対象Waveの `wsmp` だけが変わり、MIDIノート61、Fine Tune 725、減衰−2031616、DLPのループ125・2399サンプル、WVPのループ1325・3301サンプルを確認した。[RIFF検査](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/riff-changes.jsonl) · [保存ハッシュ](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/save-hashes.txt)

保存したProjectのDLS演奏と独立Waveの試聴を48 kHzのCore Audioで確認した。ピークはそれぞれ0.168778と0.157770、再演奏後もStopで0だった。各作業コピーの0〜6,144 tickのProject書き出しは先行と全バイト一致し、SHA-256は `c5e7eaac2ae55b81d7aece240840a638b8c3160f48a1385f40192b651a72b100`。試聴は出力callbackで確認し、音響録音と聴取は統合試験へ引き継ぐ。[Core Audioと範囲WAV](../../local/juce-retirement-dec01/wave-sample-numbers-fit.G9jcjI/audio.log)

共用数値入力の回帰として、英語のSegment LoopでRepeatの上下キー、Tab／Shift+Tab、Esc、時刻の入力警告、保存・別起動を再試験した。Repeat 3と3,000.125〜5,000.5 msを復元し、先行の保存SGPと全バイト一致した。[Loopの操作と別起動](../../local/juce-retirement-dec01/length-loop-candidate-en-sample-numbers-shared/)

AUv3のラック交換を修正した `dbfd179b…` で同じ独立Waveの48 kHz試聴とStop、Projectの範囲WAVを再試験した。範囲WAVは `ead2b470…` と全バイト一致した。[修正候補でのWave回帰](../../local/juce-retirement-dec01/auv3-rack-lock.X17Qkr/regression-wave/)

## 2026-12-02のDLSとWaveのSampleとInfoの本文

Sampleのラベル、ループと再生方式、2つのロック、切り詰め・圧縮の許可を数値欄と同じ `SampleForm` から描く。`PropertyFrame` のチェック、ラジオとフォーカスの描画に各コントロールの座標と状態を渡す。Infoでは3つの一行入力とPCMの読み取り専用値を `ClassicTextInput`、Informationを `ScriptSourceInput` に接続した。ラベル、Informationの枠とGUIDボタンを `InfoForm` から描く。既存のホストでTab順、GUIDダイアログと文書コマンドを仲介する。[Sample・Infoの接続](../../apps/desktop/src/editors/ProducerProperties.cpp) · [共用描画](../../apps/desktop/src/appearance/PropertyFrame.cpp)

先行候補 `dbfd179b…` とSampleを移した `f96a99c9…` で、同じ `BandProject.pro` からToneとStereoを開いた。日本語900 ptの1×／2×で、右矢印によるLoop and Releaseへの移動、押下中と解除後、数値欄・再生方式の無効とUndo／Redoを比較した。Stereoで二つのロック、固定した選択長1のままサンプル42への移動、切り詰めと圧縮の個別設定、Spaceによる確定を確認した。英語1×／2×で初回失敗時の状態表示、倍率変更時の前フレーム保持と復旧後の編集を照合した。ラベルとボタンのAX矩形が先行と一致し、字形とチェックの描線に差があった。[入力と倍率の記録](../../local/juce-retirement-dec01/wave-sample-form.XuCGC4/) · [画素差](../../local/juce-retirement-dec01/wave-sample-form.XuCGC4/pixels.log)

Sampleの保存DLPは `4679343cc3ed4ef1af082f99e79600901f3ddd98695403ba6eebfa0cc67e3205`、WVPは `65aef96fa18bada478899bb277d030719e8ba222715bdeeee972d4007afa1902`。先行で同じ操作をして保存したファイルと全バイト一致した。独立RIFF検査では、DLPの `wsmp` でループ方式1、WVPの `wsmp` でループ方式1とオプション3を確認した。WVPに書かれた `smpl` の開始は1000、終了は4999だった。[保存ファイルのハッシュ](../../local/juce-retirement-dec01/wave-sample-form.XuCGC4/save.sha256) · [保存値の独立検査](../../local/juce-retirement-dec01/wave-sample-form.XuCGC4/riff-changes.jsonl)

Infoは日本語900 pt・1×／2×でSubjectをReturn、Authorを別欄への移動で確定した。SubjectとCopyrightのTab／Shift+Tab、CopyrightとInformationのEsc、読み取り専用のサンプルレート、ToneのGUID取消し、タブ往復、Undo／Redo、保存と別起動を照合した。`波形資料` は日本語文字列を入力して確認した。先行と同一のDLP／WVPを独立復号し、変更が対象Waveの `UNFO` 内の `USBJ`、`UART`、`UCOP`、`UCMT` に限られることを確認した。[Toneの操作と診断](../../local/juce-retirement-dec01/wave-properties-fitted.yzf3vu/native-pool-dls-direct/) · [Stereoの操作と診断](../../local/juce-retirement-dec01/wave-properties-fitted.yzf3vu/native-standalone-dls-direct/) · [メタデータの独立検査](../../local/juce-retirement-dec01/wave-properties-fitted.yzf3vu/riff-info.jsonl)

候補 `bd738cef…` の英語で、Infoの初回失敗時の状態表示、倍率変更時の前フレーム保持と復旧後の入力を確認した。同じ候補のSampleとInfoの計4ケースで、48 kHzのCore AudioによるDLS演奏またはWave試聴、再演奏と両Stop後の無音を確認した。0〜6,144 tickの各Projectの範囲WAVは先行と全バイト一致し、SHA-256は `c5e7eaac2ae55b81d7aece240840a638b8c3160f48a1385f40192b651a72b100`。音響録音と聴取は統合試験に引き継ぐ。[初回失敗](../../local/juce-retirement-dec01/wave-properties-fitted.yzf3vu/info-initial-pool-dls-direct/render/runtime.log) · [倍率変更失敗](../../local/juce-retirement-dec01/wave-properties-fitted.yzf3vu/info-resize-standalone-dls-direct/render/runtime.log) · [再演奏と範囲WAV](../../local/juce-retirement-dec01/wave-properties-fitted.yzf3vu/audio-qa.log)

最終候補は `2131b42915c0c98c95ee97188972ee5a9cefa062152b2f85445e06a8d21c73ea`。共用の組版で `S/Tones` の末尾まで表示し、収まらないラベルは横幅を調整して省略する。署名済みarm64 ZIPを空の場所に展開し、4ケースの保存ファイルを開いて値と画面を1×／2×で再確認した。ZIPのSHA-256は `a2db6af4cf63ea51d1abf5bcaf2e09002b7004e6cccc9225008dac7b7146b7a5`。標準160件・比較159件のCTestが通過した。`PropertyFrame` と `ScriptSourceInput` のコンパイル依存にJUCEのヘッダーは0件だった。候補と実行資料はCT2000X8に保管した。[最終候補のハッシュ](../../local/juce-retirement-dec01/wave-properties-labels.kbQ6Q3/sha256) · [Sampleの2×画面](../../local/juce-retirement-dec01/wave-properties-labels.kbQ6Q3/native-sample-standalone-dls-direct/reopened/restored-labels-2x.png) · [Infoの1×画面](../../local/juce-retirement-dec01/wave-properties-labels.kbQ6Q3/native-pool-dls-direct/reopened/restored-labels-1x.png) · [描画・入力の依存](../../local/juce-retirement-dec01/wave-properties-labels.kbQ6Q3/paint-deps.txt) · [標準CTest](../../local/juce-retirement-dec01/wave-properties-labels.kbQ6Q3/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/wave-properties-labels.kbQ6Q3/compat-ctest.log)

## 2026-12-02のWave Propertiesの圧縮とストリーミング

浮動Propertiesの圧縮・ストリーミングを `CompressionForm` に接続した。枠、ラベル、チェック、読み取り値とスピンはReskia、数値入力はSampleと共用の `WavePropertyNumber` からAppKitに提示する。無効なTypeとAttributesも共用 `ProducerClassicComboBox` のネイティブ表示を使う。既存のホストがボタンの入力・AXと文書コマンドを仲介する。[画面と共用数値入力の接続](../../apps/desktop/src/editors/ProducerProperties.cpp)

先行は `2131b429…`、移行候補の実行ファイルは `6987c28d11a53745e282d39f9daa1608ef96b693f264ea8821144483b4d66bf1`。`BandProject.pro` からToneとStereoのPropertiesを開いた。日本語900 pt・1×／2×でToneの `CCITT A-Law` と無効な圧縮・ストリーミングを照合し、クリック後もDLPは入力素材と一致した。StereoでStreamingを有効にし、Return、Tabでの確定、スピン、Escと範囲外入力の復元、Spaceでのプリロール変更、Undo／Redo、別起動を確認した。376 msは18,048サンプルと表示した。英語の初回描画失敗・倍率変更失敗では状態表示または前フレーム保持と、復旧後の操作を照合した。[候補の署名とハッシュ](../../local/juce-retirement-dec01/wave-compression-form.mhpAmZ/sha256) · [Toneの診断と無効操作](../../local/juce-retirement-dec01/wave-compression-form.mhpAmZ/native-pool-dls-direct/edit/) · [Stereoの診断・編集・別起動](../../local/juce-retirement-dec01/wave-compression-form.mhpAmZ/native-standalone-dls-direct/) · [初回失敗](../../local/juce-retirement-dec01/wave-compression-form.mhpAmZ/initial-pool-dls-direct/render/runtime.log) · [倍率変更失敗](../../local/juce-retirement-dec01/wave-compression-form.mhpAmZ/resize-standalone-dls-direct/render/runtime.log)

1×の未編集画面で調べたラベル・ボタン・欄の合計では、Toneの30,132画素中5,802、Stereoの32,004画素中6,025に差があった。移行した数値欄は既存の枠の内側1 ptに配置した。保存WVPは先行と全バイト一致し、SHA-256は `bbb9099cd8b8861826f4dd682b68ba39dd8a0e284c1688bd371365fc6c4c428e`。独立RIFF検査では `wavh` だけが変わり、先読み3,760,000参照時間単位、フラグ10を確認した。[Toneの画素差](../../local/juce-retirement-dec01/wave-compression-form.mhpAmZ/pixels-pool-compression-1x.txt) · [Stereoの画素差](../../local/juce-retirement-dec01/wave-compression-form.mhpAmZ/pixels-standalone-compression-1x.txt) · [独立RIFF検査](../../local/juce-retirement-dec01/wave-compression-form.mhpAmZ/streaming-riff.json)

DLSリージョンまで含む候補 `37bf8b7b…` で、保存済みStereoの先読みとプリロールを別起動で再確認した。独立Waveの試聴は48 kHzのCore Audioで再演奏と両Stop後の無音を確認した。保存したProjectの0〜6,144 tickの範囲WAVは先行と全バイト一致し、SHA-256は `c5e7eaac2ae55b81d7aece240840a638b8c3160f48a1385f40192b651a72b100`。[別起動](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/latest-compression-dls-direct/reopened/) · [Core Audio](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/audio/compression/native/core.json) · [範囲WAVの照合](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/audio-validation.log)

## 2026-12-02のDLSリージョンのSample/Playback

`DlsRegionPanel` のSample/Playbackの枠、読み取り専用のサンプル長、ラベル、チェック、ラジオとスピンを `PlaybackForm` でReskiaからAppKitに提示する。ループ開始・長さは共用の `WavePropertyNumber` がAppKitの文字入力から既存の検証・文書コマンドへ送る。タブ切替で入力面とTab順を更新する。標準では比較構成のグループ枠と数値欄の描画を使わず、既存のJUCE部品が入力とAXを仲介する。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [描画とネイティブ数値入力のコンパイル依存](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/paint-deps.txt)

`BandProject.pro` からMac ToneのC4〜C7を選び、F11でSample/Playbackを開いた。日本語900 pt・1×／2×で、Wave設定を継承するとスピンとループ方式が無効になり、長さ3,600が表示された。上書きに戻し、Returnで長さ1,200と開始500、スピンで開始501を確定した。Escで入力途中の値が戻り、確定せずにTabで移動した値は保存されず、タブ往復後も501だった。右矢印でLoop and Releaseに切り替えるとフォーカスも移った。切り詰めの許可を外し、Undo／Redo、保存・別起動を確認した。英語で初回作成失敗と倍率変更失敗を起こし、AppKitの状態表示または前フレーム保持と、復旧後の編集を確認した。[操作と別起動](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/native-dls-direct/) · [AppKit診断PNG](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/native-dls-direct/edit/appkit.png) · [初回失敗](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/region-initial-dls-direct/render/runtime.log) · [倍率変更失敗](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/region-resize-dls-direct/render/runtime.log)

先行候補 `2131b429…` と同じ入力で保存したDLPは全バイト一致した。独立RIFF検査では対象リージョンの `wsmp` と `prlp` だけが変わり、方式1、開始501、長さ1,200、オプション1を確認した。保存DLPのSHA-256は `7e99d9899308c8f12fbe43baee9f77309dbaf66e66d1776b6bdec3d84e933c7c`。既存のラベルと操作位置を比較し、AppKitの数値欄は枠の内側1 ptに置いた。比較領域の合計では1×の23,859画素中4,502、2×の95,436画素中14,143に差があった。[保存ハッシュ](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/save.sha256) · [独立RIFF検査](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/playback-riff.json) · [1×の画素差](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/pixels-playback-1x.txt) · [2×の画素差](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/pixels-enabled-2x.txt)

署名済みarm64 ZIPを新規展開した候補の実行ファイルは `37bf8b7b3e30253455fd9d1bbe7d32393f5f83b25f195ff623678c48052d96d8`。ZIPのSHA-256は `907c8fed47f3099b5fede2f428b9ea8f265255352707a9ca9ed2ebd442e6d286`。標準160件・比較159件のCTestが通過した。`PropertyFrame` と `PropertyNumberInput` のコンパイル依存にJUCEのヘッダーは0件だった。[候補の署名とハッシュ](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/sha256) · [標準CTest](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/compat-ctest.log)

素材のSHA-256は `BandProject.pro` が `b761b6337575f75f3844743f14b20d5e6a7cae7491e7ce5bb71ad47dab0713b6`、`Mac Tone.dlp` が `988c7a59af8f97f9bb17b62eca93d54e75121affd159d59c576ad6b3fadf6001`、`Stereo.wvp` が `0bc2533876ffc3b2a3dc6bd896d433c5ce90549dda692b4e118c19f19667047d`。同じ候補でStereoのSample数値欄の増減、Return／Tab／Esc、保存と別起動を再試験した。保存WVPは共用化前と全バイト一致した。[起動と試験手順](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/entry.zsh) · [DLSリージョンの操作](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/playback-actions.zsh) · [Sample数値欄の回帰](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/sample-shared-dls-direct/)

48 kHzのCore AudioでDLSの再演奏と両Stop後の無音を確認した。保存したProjectの0〜6,144 tickの範囲WAVは先行と全バイト一致し、SHA-256は `3b68676a9d2b6f10a45ed51d643d905bee8f375d2b5c5fb089a6b287841b7e73`。圧縮・ストリーミングとSample/Playbackの音響録音・聴取は統合試験に引き継ぐ。[Core Audio](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/audio/region/native/core.json) · [範囲WAVの照合](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/audio-validation.log)

次に移す「リージョン」タブの初期表示も同じ候補で採取した。Phase Group ID、Wave ChannelとRoot Noteは初期状態で無効。Phase Groupを有効にしてIDとMaster、Multichannelを有効にしてWave Channel、各上書きチェックを有効にして入力欄を比較する。[次回の比較画面](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/native-dls-direct/edit/region.png) · [AXの初期状態](../../local/juce-retirement-dec01/dls-region-playback-fit.oq5yy1/native-dls-direct/edit/region.ax.txt)

圧縮・ストリーミングとSample/Playbackの候補、素材、検証結果はCT2000X8に保管した。コピー先で署名と検証資料のSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-wave-region-2026-12-02.tsv)

## 2026-12-02のDLSリージョンのWave Linkと上書き

`DlsRegionPanel` の「リージョン」を `RegionForm` に接続した。枠、チェック、スピン、ラベルと無効な上書き値はReskia、Phase Group ID・Root Note・減衰・Fine Tuneの入力はAppKitを使う。Wave Channelの欄と候補は共用のReskia面に接続し、開いた候補を既存のProperties診断から採取できるようにした。標準構成から旧グループ枠と減衰・Fine TuneのJUCEテキスト欄を外した。スライダーは既に移行したものを使用し、文書更新・検証・入力とAXの既存ホストを引き継いだ。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [描画・入力のコンパイル依存](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/paint-deps.txt)

先行候補 `37bf8b7b…` と移行候補で、`BandProject.pro` のMac ToneのC4〜C7を同じ素材から開いた。日本語900 pt・1×／2×で、Phase Groupの無効、有効化とReturn、スピンによるID 25、Master、Multichannel、Wave ChannelのEscと右の確定を比較した。Tabで未確定のPhase Group IDとFine Tuneは文書に反映されず、フォーカスは順にMultichannelとRoot Noteに移った。減衰12.3 dB、Fine Tune −7.25、Root NoteのC#5からD5へのスピン、Undo／Redo、保存と別起動を確認した。[先行の操作](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/baseline-dls-direct/edit/) · [操作と診断](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/native-dls-direct/edit/) · [再現手順](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/link-actions.zsh)

署名済みarm64 ZIPを空の場所に展開した候補の実行ファイルは `c8d5331217b748e1de7a3fd198f2063e80fe39a2bb03b531f8a0b43aeb884d53`。ZIPのSHA-256は `4dc17fac5ce139af7a38bec0b7514398ddcaab59a81df351197934e47fe3f35b`。標準160件と比較159件のCTestが通過した。入力素材は前項のSample/Playbackと同じものを使った。[候補のハッシュ](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/sha256) · [標準CTest](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/compat-ctest.log)

保存DLPは先行と全バイト一致し、SHA-256は `09b646b7af783a890c13dfc753ad167c82b8a08de944689310f0e60c2bc6119d`。独立RIFF検査で変更が対象リージョンの `wlnk` と `wsmp` に限られることを確認した。Wave Linkはフラグ3、位相グループ25、チャンネル2、Root NoteはMIDI 62、減衰8,060,928、Fine Tune −725。ループとWaveプール参照は入力と一致した。[別起動](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/native-dls-direct/reopened/) · [保存ハッシュ](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/save.sha256) · [独立RIFF検査](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/region-riff.json)

既存のラベル、コンボ、チェック、スライダーとスピンのAX矩形は先行と一致した。4つのAppKit数値欄は元の枠の内側1 ptに置いた。比較領域の合計では無効時1×の23,623画素中3,081、2×の94,492画素中9,849、保存後2×の80,812画素中6,627に差があった。無効な減衰・Fine Tuneの値は比較元と同じ文字色と背景色で描いた。[無効時1×](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/pixels-disabled-1x.txt) · [無効時2×](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/pixels-disabled-2x.txt) · [保存後2×](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/pixels-saved.txt)

英語で本文とWave Channel一覧の初回生成・倍率変更を失敗させた。初回はAppKitの状態を表示し、倍率変更時は直前のフレームを保持した。本文は復旧後にPhase Group IDの上限65,535、範囲外の減衰999からの復元、続けて8.2 dBの確定を確認した。一覧は復旧後にEscで元の値を保持し、右を確定するとWave Channelにフォーカスが戻った。[本文の初回失敗](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/region-initial-dls-direct/render/) · [本文の倍率変更失敗](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/region-resize-dls-direct/render/) · [一覧の初回失敗](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/channel-initial-dls-direct/render/) · [一覧の倍率変更失敗](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/channel-resize-dls-direct/render/)

48 kHzのCore AudioでDLSの再演奏と両Stop後の無音を確認した。保存Projectの0〜6,144 tickの範囲WAVは先行と全バイト一致し、未編集Projectの範囲WAVとは異なった。SHA-256は `ad8f0263ad382e4860b9d45cc56ed9df84fb99856141a8d6d872a9008c328d78`。同じ候補でSample/Playbackの編集、Undo／Redo、保存と別起動も再試験し、保存DLPは単独移行時と全バイト一致した。音響録音と聴取は統合試験に引き継ぐ。[Core Audio](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/audio/native/core.json) · [範囲WAV](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/audio-validation.log) · [Sample/Playbackの再試験](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/playback-dls-direct/)

英語のWave Channel一覧の診断PNGを通常のAppKit面から採取した。未知のビットマスクを入れた検証素材では `Mask 100` が表示され、一覧をEscで閉じた後のDLPは入力・先行候補と全バイト一致した。先行と最終のProject間の差は、テスト用DLPの参照時刻を記録した `filh` のFILETIMEだった。候補・素材・検証資料はCT2000X8に保管し、署名とSHA-256を確認した。[Wave Channel一覧の診断PNG](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/channel-diagnostic-dls-direct/render/channel-appkit.png) · [未知のチャンネルマスクの照合](../../local/juce-retirement-dec01/dls-region-link-fit.7rGxiO/channel-mask-verification.json) · [保管台帳](../../local/external-storage/juce-retirement-dls-region-link-2026-12-02.tsv)

次回の比較基準として、同じ展開候補で `Motif Workflows.pro` の `accordion` の「モチーフ」「ループ」「境界」を日英2×で採取した。タブ往復後に元のAX値へ戻り、Projectと参照ファイルのSHA-256が入力と一致した。[日本語の本文](../../local/juce-retirement-dec01/motif-properties-reference.irQFBC/ja/) · [英語の本文](../../local/juce-retirement-dec01/motif-properties-reference.irQFBC/en/)
