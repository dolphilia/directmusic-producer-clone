# DLS・Wave Sample・Note Colour・汎用プラグインのスライダー

DLS Region、Wave Poolと独立WaveのSample、Note ColourのRGB、汎用プラグインの連続値・数値段階を共用のスライダーに移した。入力範囲、操作中の値、キーとホイール、AXをアプリ側で管理する。DLSとWave Sampleは解放時に文書を更新し、Note Colourと汎用プラグインは親のReskia面で描く。プラグインに渡すジェスチャーとダブルクリックでの初期値復帰を共用部品へ接続した。[値・操作・AX](../../apps/desktop/src/appearance/PropertySlider.cpp) · [汎用プラグイン](../../apps/desktop/src/appearance/PluginParameterEditor.cpp)

署名済みarm64展開候補は `3cc286729556195073afca56fb670afdfa59a1df975d244e23dc51355a56b13f`、ZIPは `47bd2edeef720f26e67cd1db16bf420df910db04d88c2428efcc4575a9fe8f4a`。標準160件と比較159件のCTestが通過した。標準の製品オブジェクトからの `juce::Slider` 生成参照は0件。描画専用59オブジェクトのJUCEヘッダー参照も0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-application-value-sliders-signed.Do2bfj/) · [外付け保管台帳](../../local/external-storage/juce-retirement-application-value-sliders-2026-12-04.tsv)

英語のDLS Regionはつまみが44.70 dBを示す間も入力欄が0.0 dBを保持し、解放時に44.7 dBに変わった。日本語のWave Poolと独立Waveでは解放時の値がそれぞれ51.6 dBと51.4 dBで先行と一致した。9状態のAX、DLS RegionとWave Poolの347,790画素、DLP・WVP 3件の保存は対応する先行と一致した。独立Waveでは各状態の63,130画素中16画素に差があった。別起動で保存値を確認した。48 kHzの範囲WAVは3例とも全バイト一致し、実機のコールバックで再演奏と両Stop後のピーク0を確認した。[DLS・Wave Sampleの画素と保存](../../local/juce-retirement-dec01/appkit-dls-wave-value-sliders-proof.NofKuz/stable-comparison.txt) · [範囲WAVと実機コールバック](../../local/juce-retirement-dec01/appkit-dls-wave-value-sliders-proof.NofKuz/audio-stable/)

英語のNote Colourで赤をドラッグし、16進表示 `B00AFF`、取消し、カスタム色への追加、Undo／Redo、保存と別起動を照合した。3状態のAXと210,192画素、保存SGPは先行と一致した。英語2×と日本語1×のParameter Probeは0.65からダブルクリックで0.20へ戻り、0.50を保存して別起動した。日本語では割当とパラメーター面の初回作成失敗から復旧した。英語の4状態のAXと166,400画素、範囲WAVは先行と一致した。日本語のRouting ProbeはBypassを解除して別起動した。3試行の48 kHz再演奏では、音声処理の期限超過と外部コールバック欠落は0件、停止後のピークは0だった。[RGBと汎用エディターの比較](../../local/juce-retirement-dec01/appkit-colour-plugin-value-sliders-proof.if5qTe/stable-comparison.txt) · [日本語を含むプラグイン試験](../../local/juce-retirement-dec01/appkit-colour-plugin-value-sliders-proof.if5qTe/plugin/)

後続の `c598cde6…` で独立Waveの描画レールの両端を合わせ、3状態の画素とAXが先行と一致した。[独立Waveの再試験](macos-juce-retirement-project-tree-row-input-layout-2026-12-04.md)
