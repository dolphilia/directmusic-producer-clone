# 0006 C版の技術基盤と試作の受入条件

2026-11-28（日本時間）採用。最初の対象はmacOS arm64。Rust試作と同様に、アプリ側で複数文書の操作と自作UIを管理する。最初は既存のC ABIから現行C++の文書・保存・再生処理を使い、同じ操作を照合できるようにしてから各処理をCへ移す。操作・保存・再生の主な比較基準は、対応するソースを固定した現行Mac版のReleaseとする。 [Rust試作の技術基盤](../notes/rust-technology-foundation-2026-11-26.md) · [現行の受入計画](../plans/macos-windows-gui-followup-9ceedcdd-plan.md)

## 採用技術と理由

| 領域 | 採用技術と理由 |
| --- | --- |
| 言語・ビルド | アプリ本体と移植する処理はC17。ルートCMakeの任意ターゲットとして `apps/c-prototype` に試作を置き、CTestで検証する。AppKitとの接続は小さなObjective-C実装をC ABIで呼ぶ。既存のC ABIを使うことで、GUIと文書・再生処理を段階的に差し替えられる。 [既存C ABI](../../apps/rust-prototype/bridge.h) |
| ウィンドウ | **GLFW**でウィンドウ、イベントループ、ポインター、リサイズ、表示倍率を扱う。macOSではGLFWのネイティブAPIから `NSWindow` を取得し、描画用レイヤーとIME用ビューを接続する。 [GLFWのネイティブアクセス](https://www.glfw.org/docs/latest/group__native.html) |
| 文字・図形・SVG | **Reskia**のC APIを使う。SkiaのCanvas、SkParagraph、SVG DOMをGPU描画とCPUラスタ描画で共有し、文字幅、折り返し、キャレット位置と入力判定に同じ計算結果を使う。参照するローカルチェックアウトは `/Users/dolphilia/Documents/github/reskia`。 [Reskia](https://github.com/dolphilia/reskia) |
| レイアウト | **Yoga**を公開C APIから使う。Project Tree、文書領域、Properties、フォーム、ツールバーの伸縮と行送りを担当し、必要な文字寸法はReskiaで測る。Splitterの状態や、Timelineのtick・拍・ズーム・ドラッグ判定はアプリ側で管理する。 [YogaのC API](https://github.com/react/yoga/blob/v3.2.1/yoga/YGNode.h) · [外部計測との接続](https://www.yogalayout.dev/docs/advanced/external-layout-systems) |
| 日本語IME | **AppKitの `NSTextInputClient` を実装するビューとCラッパー**を使う。Ultimate EditorのP1方式に沿って、表示と編集状態をアプリ側に置いたまま、OSの入力ソース、周辺文字列、置換範囲、候補位置を扱う。 [Appleの入力プロトコル](https://developer.apple.com/documentation/appkit/nstextinputclient) |
| 文書・音楽処理 | `music`、`formats`、`project`、`engine` の責務と依存方向を保ってCへ移植する。時刻・拍子・和声から始め、RIFF／SMF／WAV、互換文書と履歴・参照、再生処理へ進む。既存のProject表現、未知RIFFチャンクとパディング、固定Seedの生成、保存失敗後の再試行を比較できるようにする。 [リポジトリ構成](../architecture/repository-layout.md) · [RIFF実装](../../modules/formats/src/riff.cpp) |
| 音声・MIDI | macOSの本経路は **Core Audio HAL＋Core MIDI**。音声フレームの出力時刻とMIDIのホスト時刻を対応づけ、機器変更時の遅延を確認する。他OS向けの共通音声I/Oが必要になった段階で **PortAudio** を使う。出力バッファ先頭の推定再生時刻とアンダーラン等の状態を取得できるため、外部MIDIとの同期を照合しやすい。各OSのMIDI実装は音声I/Oと独立させる。 [Rust版の実測](../development/rust-prototype-cpal-2026-11-26.md#音声と仮想midiの送出時刻の照合) · [PortAudioのC API](https://portaudio.com/docs/v19-doxydocs/portaudio_8h.html) |
| VST3／AU | 固定版の **JUCE**をC ABI経由でプラグインホストに使い、既存の探索、バス構成、状態保存、発音、エディタ接続を利用する。JUCEを外す可能性は、別のホスト実装で同等の機能を確認できる段階で再検討する。 [現行のホスト実装](../../apps/desktop/src/playback/PluginRack.cpp) · [依存ライブラリと利用条件](../../THIRD_PARTY_NOTICES.md) |

## 描画経路とmacOS連携

- **GPUを標準にする。** ReskiaのGaneshからOpenGL ESを呼び、ANGLEのEGLでMetalバックエンドを明示選択して `CAMetalLayer` に表示する。参照したReskiaの `3a5ced1c` ではGaneshのGLソースがCMakeから除外されている。GLESのビルド設定、関数ローダーからのコンテキスト生成、GLフレームバッファからのSurface生成をReskia側で接続する。 [ANGLEのMetal拡張](https://chromium.googlesource.com/angle/angle/+/main/extensions/EGL_ANGLE_platform_angle_metal.txt) · [Reskia側の改修用プロンプト](../plans/reskia-angle-ganesh-prompt.md)
- **CPUは選択式の代替経路にする。** ReskiaがCPUメモリへラスタ描画し、その画像を `CGImage`／`CALayer` 経由で同じGLFWウィンドウに表示する。GLFWで `GLFW_NO_API` のウィンドウを作り、GPUでは描画側がEGLを管理する構成を試す。起動時に両経路を明示指定でき、通常起動でGPU初期化が失敗したときはCPUで操作を続けられることを確かめる。 [GLFWのコンテキストとウィンドウ](https://www.glfw.org/docs/latest/context_guide.html) · [CALayerの画像表示](https://developer.apple.com/documentation/quartzcore/calayer/contents)
- **IME用ビューはGLFWのCocoaビュー配下に置く。** 編集時のキーはAppKitに渡し、選択範囲、変換中の文字列、確定・取消し、周辺文字列、候補矩形をCの編集状態とやり取りする。AppKitのUTF-16範囲とC側のUTF-8位置を変換し、画面座標へ変換する候補矩形にはReskiaのキャレット位置を使う。IME確定時の入力欄内のUndoと、項目を文書へ反映したときの文書別Undoの境界を保つ。参照元は `/Users/dolphilia/Documents/github/reml-history/tooling/experiments/ultimate-editor-macos` の `docs/adr-002-p1-responsibility.md` と `prototypes/p1-custom-canvas-editor/native/input_bridge.m`（`288267df`）。

## 試作の受入条件

| 試作 | 確認する操作と結果 |
| --- | --- |
| 描画とレイアウト | 最小ウィンドウで日本語ラベル、矩形・曲線、SVGを両経路で表示する。GPUでは実際のANGLEレンダラーとMetalの選択を記録する。明示CPUとGPU初期化失敗時のCPU切替、Retina 2倍の900／1280 pt、リサイズと表示倍率変更、ツールバーの行送り、SplitterとTimelineの表示・クリック位置を照合する。 |
| 文書と日本語IME | `EditPosition` を開き、ノートを1音移動してUndo／Redo、再生・停止、保存、別起動での復元まで通す。`Close Study` の2文書で前面、Properties、編集・保存・再生の対象、文書別履歴、フォーカスを確かめる。名前欄と複数行のScript Sourceで、候補位置、選択範囲の再変換、確定・取消し、スクロール後の追従、文書切替、Enter／Space／Escの誤配送がないこと、保存後の日本語と改行の復元を照合する。 [EditPosition](../development/rust-prototype-cpal-2026-11-26.md#editpositionの現行releaseとの直接照合) · [2文書試験](../plans/rust-reconstruction-plan.md#5-最初の2文書試験) · [Script Source](../development/rust-reconstruction-script-viewport-2026-11-28.md) |
| 音声・MIDI | 既存エンジンとJUCE出力の結果を基準に、Core Audio HALへ切り替える。同じ `Stage`、音源、機器を使い、48 kHz／256・512 framesで描画経路と音声経路を一条件ずつ比較する。再生・停止・再開と機器切替・切断からの復帰、描画時間、コールバックの処理期限超過・欠落、停止時のMIDI消音、音声とMIDIの時刻差、WAV／SMFを照合する。仮想MIDI、物理接続、実音の録音と聴取はそれぞれ結果を記録する。 [既存の描画・音声計測](../development/rust-prototype-cpal-2026-11-26.md#midi時刻補正後の描画と音声出力の比較) · [停止時のMIDI回帰](../development/rust-reconstruction-midi-teardown-2026-11-28.md) |
| プラグインとC移植 | JUCE経由でVST3／AUの発音、状態保存と別起動での復元、エディタ開閉後のフォーカスを確認する。Cへ移した領域は同じfixtureで差し替え、現行版と保存バイト、イベント時刻、PCMを照合する。文書の保存失敗と再試行、参照欠落からの復帰も含め、機能範囲に応じてWGUI-17とS1〜S6へ広げる。 [現行の受入計画](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#WGUI-17-統合受入) · [S1〜S6の定義](../plans/directmusic-producer-macos-reconstruction-plan.md#8-代表的な受入シナリオ) |

依存は採用するコミットを固定し、取得方法を一つにする。構成・コンパイル・起動、実機GUIとIME、コールバック上の発音、保存・別起動、書き出しと実機入出力は、どこまで確認したかを対応づけて記録する。ビルドと作業コピーには既存の外部ディスク手順を使う。 [開発環境](../development/building.md) · [外部ディスクの開発手順](../development/external-storage.md)
