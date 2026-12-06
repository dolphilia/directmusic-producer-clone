# AudioPath DesignerのEffect Properties

段階2。Effect Propertiesを共用の `TextChoiceContent` に接続した。Reskiaの専用ビューが本文・ラベル・枠・ボタンを描き、AppKitがEffect Typeの読み取りと選択、Instance nameの編集、フォーカスとAXを扱う。名前を保存する既存のAudioPath編集には、先行と同じく前後の空白を除いた値を渡す。登録済みのSendはSend Propertiesを開く。[入力と描画](../../apps/desktop/src/appearance/TextChoiceContent_mac.mm) · [画面の入口と編集](../../apps/desktop/src/editors/AudioPathEditor.cpp)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `c3148b1a8c9bb86f93915b058df98f68085004a19f5a9e9b5102d61504f67547` |
| 比較用ZIP | `51acf5ab56dbb4e15fbd9acdbe02fbf7d4ce8def00c4522d27c5b07033f44625` |
| 展開済みarm64実行ファイル | `8af42a7c32afecc01f1159db13e3715dc18a7e42dc336e066d97b341e7e9ae7c` |
| アドホック署名済みZIP | `0bbec9f2965fab147c8f859099142c6547896f196ce27585e34f5d6d3d8b555a` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Path Designer Proof.pro` | `6de47a50683c6e4df35ce08c1a86774601f16caed58f93986b0c677a6adc3f69` |
| `Path Study.aup` | `8f48daa52030adbe46fecdf7e220e1659a89758fbe5452407f015d99ef4874a7` |
| `Send Arrangement.sgp` | `355b7dcdbf74a69bf0445330d39c5f5cd44f27e80147591e88bbd9d613be66e2` |

空の出力先へZIPを展開し、arm64と `codesign --verify --deep --strict` を確認した。共用フォームとAppKitボタンのコンパイル依存にJUCEヘッダーはなかった。標準ReleaseのCTest全160件と比較構成の全159件が通過した。[署名と依存](../../local/juce-retirement-dec01/audiopath-effect-properties-final-candidate/) · [標準ReleaseのCTest](../../local/juce-retirement-dec01/audiopath-effect-properties-final-release-ctest.log) · [比較構成のCTest](../../local/juce-retirement-dec01/audiopath-effect-properties-final-compat-ctest.log)

## 表示と保存

`Path Designer Proof.pro` の作業コピーを開き、Treeの `Path Study.aup` のEffects ListからFileOutputの `First Take` を選んだ。同じBufferにWaves Reverbを追加し、各Effect Propertiesを開いた。英語1280 pt・2×では先行と同じ位置に開き、FileOutputは386×234 pt、Waves Reverbは350×234 ptだった。画面全体の差はFileOutputが361,296画素中26,268、Waves Reverbが327,600画素中25,995だった。FileOutputのEffect Type欄は27,192画素中9,532、名前欄は同じ27,192画素中9,306に差があった。濃い文字の幅は `FileOutput` が125→129 px、`First Take` が116→120 pxになり、どちらも左端が1 px、上端が3 pxずれた。Applyに初期フォーカスを置き、TabはCancel、Effect Type、Instance name、Applyの順だった。Effect Typeの値はAXでも名前付きの読み取り専用テキストとして取得できた。[先行候補](../../local/juce-retirement-dec01/audiopath-effect-properties-reference2/) · [新候補の画面と入力](../../local/juce-retirement-dec01/audiopath-effect-properties-final-full/) · [文字の測定結果](../../local/juce-retirement-dec01/audiopath-effect-properties-final-ink.txt)

Effect Typeを選択して入力や削除を行うと、元の効果名を保持した。名前欄には254文字と絵文字1文字を貼り付け、その先の文字が入らないことを確認してEscで取り消した。FileOutputを `File Output あ 😀`、Waves Reverbを `Waves Reverb Label` に変更した。先行と新候補の改名後のAUPは両方とも全バイトが一致し、Undo／Redoと別起動後のフォームで同じ名前を確認した。独立RIFF照合ではそれぞれの改名差は対象効果の `LIST UNFO` 内の `UNAM` に限られた。[入力、履歴と別起動](../../local/juce-retirement-dec01/audiopath-effect-properties-final-full/) · [RIFFと保存値の照合](../../local/juce-retirement-dec01/audiopath-effect-properties-final-summary.json)

英語1280 pt・1×と日本語900 pt・1×／2×でも両タイプの表示、Tabと読み取り専用欄のキー操作、Escによる取消しを確認した。[英語1×](../../local/juce-retirement-dec01/audiopath-effect-properties-final-en1/) · [日本語1×](../../local/juce-retirement-dec01/audiopath-effect-properties-final-ja1/) · [日本語2×](../../local/juce-retirement-dec01/audiopath-effect-properties-final-ja2/)

未対応効果の試験では、作業コピーの `First Take` の `fxhr` 内の効果クラスGUIDだけを未知値に差し替えた。Effect Typeは `Unsupported effect`、Instance nameは `First Take` を表示し、両方の欄で入力と削除を試しても値を保持した。Apply後に保存した新旧AUPは入力と全バイトが一致し、SHA-256は `a3109c1f791d77902ba168c2b586300ae456f295d39ff99dcc6fe19db84a974e` だった。[先行候補の無変更保存](../../local/juce-retirement-dec01/audiopath-effect-properties-reference-unsupported/) · [新候補の読み取り専用欄と無変更保存](../../local/juce-retirement-dec01/audiopath-effect-properties-final-unsupported-recheck/)

## 診断と復旧

`--snapshot-project-choice` の772×468 pxのPNGと英語2×の実画面を照合した。361,296画素中479画素に差があり、最大RGB差は1だった。`PRODUCER_AUDIOPATH_EFFECT_PROPERTIES_SURFACE_FAILURE=initial` で最初のサーフェス作成を失敗させ、AppKitの状態表示を撮影した。`resize` で同じ画面を2×→1×→2×と往復して前フレームの保持を確認し、往復後は361,296画素が全て一致した。両試行で復旧後に名前を変更し、保存、Undo／Redo、別起動を照合した。[診断PNG](../../local/juce-retirement-dec01/audiopath-effect-properties-final-diagnostic/) · [初回失敗](../../local/juce-retirement-dec01/audiopath-effect-properties-final-initial/) · [倍率往復](../../local/juce-retirement-dec01/audiopath-effect-properties-final-resize/)

同じ共用フォームを使うInsert Sendで候補欄と減衰欄のTab順と取消しを再試験した。Projectの全ファイルが入力時のハッシュと一致した。[Insert Sendの回帰試験](../../local/juce-retirement-dec01/audiopath-effect-properties-final-send-regression/)

## Core Audioと範囲WAV

FileOutputとWaves Reverbを改名したAUPを各候補でPrimaryの `Send Arrangement.sgp` に組み込み、保存SGP内で同じAUPを照合した。0〜3,072 tickの48 kHz・16-bitステレオWAVは96,000フレームで両候補の全バイトが一致した。SHA-256は `47dc0aa8cb6e851211976b54f4734449d0fff7f0915ef8414e3196e08e93cb02`。MacBook Proのスピーカーを出力とする48 kHz Core Audioでは初回と別起動後ともにDLS発音72,000フレーム、ピーク0.061389360576868、2秒で自然終了した。終端ピークとルーティング欠落、描画期限超過、外部コールバック欠落は0だった。物理画面間の移動と音響録音・聴取は統合試験で確認する。[先行候補のCore AudioとWAV](../../local/juce-retirement-dec01/audiopath-effect-properties-final-audio-reference/) · [新候補のCore AudioとWAV](../../local/juce-retirement-dec01/audiopath-effect-properties-final-audio/) · [独立照合](../../local/juce-retirement-dec01/audiopath-effect-properties-final-summary.json)
