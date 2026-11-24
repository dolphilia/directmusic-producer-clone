# UIF-06-26 Patternの再生中のVariation番号と位置線

## 原版の操作と観測範囲

O。図30・31を個別に目視した。いずれも1280×752 px。SSBirdでPChannel 12を展開し、3だけを表示した図30では `Play From Start` の後に3の数字が赤くなり、C5のノートと `Note 00:01.350` が見える。空の4だけを表示した図31でも4の数字が赤くなり、位置線はさらに右にある。両試行とも自然終了して再生ボタンが復帰した。本文と2図のSHA-256を `4eb821833a48bb37c34deb042c9e6c895f0d994c` と照合した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part.md#新規-part-の-variation-と再生表示) · [図30](../../legacy/windows/docs/analysis/original-gui/figures/partf-30-playing-var3.jpg) · [図31](../../legacy/windows/docs/analysis/original-gui/figures/partf-31-playing-empty-var4.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-26/reference.sha256)

D。原版Helpは赤を試聴中のVariationに使い、空のVariationも無音で試聴できるとする。O。補足の原版試験ではSegmentエディターの `Play From Start` から単独表示のVariationを比較し、PChannel 13のMIDIイベントが変わった。図30・31の試行自体にはPart別の発音記録がない。[同梱Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/variationbuttons.htm) · [別素材でのVariation別MIDIの比較](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-order.md#segment-loop-なしでの連続再生)

## macOS Release版の実装と照合

L。UIF-06-25の3／4の保存版を幅ごとに複製した。修正前は空の4で位置線が進み、3.600秒で再生ボタンが戻った。4の数字は再生中も白だった。修正版は対象SegmentのTimelineから試聴を始めると、Patternの最初の表示に保存されたVariationの選択をPartRefごとに演奏へ渡す。単独表示では空のVariationも選択として保持する。複数を表示した場合は、表示範囲の演奏候補を選択に使う。再生準備が返した番号を再生位置と照合し、数字を赤くし、アクセシビリティの説明に `Playing` を付けた。停止時は番号の色をノートの有無に応じた黒／白に戻す。[修正前](../../local/evidence/ui-fidelity/UIF-06-26/baseline-playing-1.jpg) · [試聴の開始](../../apps/desktop/src/Main.cpp#L1506) · [選択の実装](../../apps/desktop/src/playback/StylePlayback.cpp#L173)

L。1280／900 ptで、PChannel 12の3だけと4だけの4試行をそれぞれ別起動した。各試行で開始時の数字、再生中の赤字、2時点での位置線の前進、自然終了時の黒／白と緑の再生ボタンを画面とアクセシビリティの両方で照合した。C5を選択した最終ビルドの再試行は1.077秒で3が赤く、目印と `Note 00:01.350` が見えた。900 ptで空の4は1.088秒でも赤字で、ピアノロールにノートが出なかった。どの試行も3.600秒、4,608 tickで自然終了し、画面のOffsetは0に戻った。[最終ビルドで3を試聴](../../local/evidence/ui-fidelity/UIF-06-26/wide-final-var3-playing-late.jpg) · [900 ptで空の4を試聴](../../local/evidence/ui-fidelity/UIF-06-26/narrow-var4-playing-late.jpg) · [自然終了](../../local/evidence/ui-fidelity/UIF-06-26/narrow-var4-ended.jpg) · [画面状態](../../local/evidence/ui-fidelity/UIF-06-26/accessibility.json)

L。各幅でWave/MIDI Export Toolbarから収録を待機し、`Play From Start` から自然終了までのSMFを読み取った。3ではPChannel 12にC5（MIDIキー72）のNote Onが1,728 tick、Note Offが1,919 tickに入った。空の4では12のノートが0件。他チャンネルのイベントとConductorは一致し、同じVariationのSMFは両幅で全バイト一致した。48 kHzのCore Audio callbackでは全試行でDLS PCMを生成した。[1280 ptの3のSMF](../../local/evidence/ui-fidelity/UIF-06-26/wide-var3.mid) · [1280 ptの4のSMF](../../local/evidence/ui-fidelity/UIF-06-26/wide-var4.mid) · [画素・MIDI・callbackの検証](../../local/evidence/ui-fidelity/UIF-06-26/verification.json)

L。各試行のPRO・SGPを含む22ファイルはUIF-06-25の入力と全バイト一致した。通常の範囲WAVは試聴の表示選択から独立し、0〜4,608 tick、48 kHzの出力4本は前回の書き出しとも一致した。既存のEmbedded Pattern Track試験に、単独表示での反復、空のVariation、通常演奏との比較を追加した。Release CTestは145件成功。[保存とWAVの検証](../../local/evidence/ui-fidelity/UIF-06-26/verification.json) · [回帰試験](../../tests/segment_ref_tests.cpp#L554) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-26/ctest-final.log)

## 受入と残項目

図30・31の単独表示で、ノートのある3と空の4の再生中の赤字、位置線、自然終了後の復帰を修正して受入。実機Windowsでの再実行、原版のPart別音響、Macの実音の録音・聴取は未照合。複数Variationでの選択履歴とVar Switch Pointによる途中切替は、それぞれの原版資料のケースで照合する。次は図32〜35のChordの `Keep Constant`。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
