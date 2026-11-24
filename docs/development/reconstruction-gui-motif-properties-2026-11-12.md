# MotifのPropertiesと保存した境界での重ね再生

2026-11-12（日本時間）。GUI-05DのMotifをmacOS arm64のReleaseで照合した。原版5.3.0.900の `accordion` を選んだ撮影（O）を基準に、浮動Propertiesに `Motif`／`Loop`／`Boundary` を並べた。Macの合成Projectは `Motif Workflows`。4/4・60 BPMの `Host`、4/4の `accordion`、1拍5 Gridの3/8の `fiddle` を使った。[原版UI04の3タブとTree](../../legacy/windows/docs/analysis/original-gui/ui-04-style-motif.md#accordion-のプロパティと選択) · [合成入力](../../local/evidence/gui05d-motif/fixture.cpp)

## Propertiesの操作と保存

| 操作 | Releaseでの確認結果 |
| --- | --- |
| Treeでaccordionを右クリックしてPropertiesを開く | 浮動窓のタイトルと3タブを確認した。最初は1小節、Startが1:1:1:0、Variationリセットがオン、Repeats 0でループ端点とリセット操作が無効。BoundaryはBeat、Quick Responseがオン、Alignは無効 |
| Motifの名前を入力してEsc、StartとVariationを編集 | Escでaccordionへ戻った。Startを1:1:2:0へ変更し、Variationリセットをオフにした。時刻の4欄は一組としてReturnで確定し、Escで一組を復元する |
| Repeats、Infinite、ループの両端を編集 | Repeats 2からInfiniteにすると回数欄が無効になり、オフに戻すと2を復元した。Loop Startを1:1:3:0、Loop Endを1:3:1:0へ変更した。EndはBarとBeatを続けて入力し、一度のReturnで確定した |
| Boundaryの変更と履歴 | BeatからBarlineへ変更し、Beatに戻した。After Prepare Timeの確定、UndoでQuick Response、RedoでAfter Prepare Timeを確認し、最後はQuick Responseに戻した |
| 別起動と選択の追従 | 3タブに保存値が戻った。fiddleのStartにGrid 5・Tick 76を入れ、UndoでGrid 1・Tick 0を復元した。浮動窓を開いた状態でTreeのaccordionを選ぶと、タイトルとBoundaryがaccordion・Beatに切り替わった |

Styleの保存前後は6バイトだけが変化した。Variationの保持は `ptnh` の `DMUS_PATTERNF_PERSIST_CONTROL` を使い、`mtfs` はRepeats／Start／Loop Start／Loop End／Resolutionが `2 / 192 / 384 / 1536 / 4096` になった。Patternとfiddle、両所有Bandの内容を含む他のバイト、HostとDLSのSHA-256は一致した。保存後のProjectと3文書のSHA-256は別起動と再演奏の後も一致した。[独立検査](../../local/evidence/gui05d-motif/verify.py) · [SDKのPatternフラグ](https://learn.microsoft.com/en-nz/previous-versions/ms808077%28v%3Dmsdn.10%29) · [SDKの境界フラグ](https://learn.microsoft.com/en-nz/previous-versions/ms808252%28v%3Dmsdn.10%29)

## 48 kHzの再演奏

保存済みProjectを別起動し、Pattern Editorの `Saved Boundary` で試聴した。Motif所有Bandの負値PCMを右、Style所有Bandの正値PCMを左に割り当てた。単独accordionの右チャンネルで8音を照合した。最初の音を0 frameとすると発音は0／12,000／36,000／84,000／108,000／156,000／180,000／228,000 framesで、各6,000 frames。Startより前の音を飛ばし、ループの2回反復とループ後の音を保存値から計算した結果に一致した。

Hostを再生中にaccordionを予約すると、Primaryの第2拍、開始から48,000 framesで右の発音が始まった。もう一度重ねたときは開始21秒のBeatで始まり、右に7音を出力した時点で個別Stopを確認した。Primaryの左出力は継続した。所有Bandを持たないfiddleの単独試聴はStyleのBandから左だけに12,000 frames出力した。WAVは3,911,168 frames。録音先を選ぶMIDIパネルの操作が途中で止まったため、この回の時刻・発音判定には演奏WAVとCore Audioの計測を使った。[演奏WAV](../../local/evidence/gui05d-motif/output/Layered.wav) · [再生の時系列](../../local/evidence/gui05d-motif/replay-series.jsonl) · [独立検査の結果](../../local/evidence/gui05d-motif/verified.json)

Macの新規Motifは、撮影の初期表示に合わせてBeatを採用した。既存の `mtfs` は保存済みビットで表示する。別の原版サンプルで記録されたResolution 1は値を保持し、境界ビットに従ってImmediateを表示する。 `Use Segment's Default` は重ね先のSegmentの境界を使う。Variationリセットは試聴を起動するたびに選択履歴へ適用する。After Prepare TimeとCut Offは保存に対応し、手動試聴はコンパイル済みの演奏を予約する。原版の準備待ち時間や手動SecondaryのCut Offの作用はGUI-04Dの照合範囲に残る。音響録音・聴取はR0-04で扱う。[旧Motifの保存値と観測](../../legacy/windows/docs/analysis/motif-contract.md) · [GUI-04Dの残作業](../plans/original-gui-fidelity-plan.md#gui-04の区切り)

Debug／ReleaseのCTest各137件、core ASan／UBSan 136件が成功した。既存の試験で、短いPatternヘッダー、未知ビットと末尾の保持、Default境界の継承、連続するMotif試聴でのVariationリセットと保持を確認した。[形式の回帰試験](../../tests/style_tests.cpp) · [試聴の回帰試験](../../tests/style_playback_tests.cpp)
