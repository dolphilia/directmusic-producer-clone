# UIF-06-39 リンク解除後のVariation 1／2の演奏とMIDI収録

## 原版の図と入力

O。図26・27を個別に目視した。再生中の13は選ばれた1または2が赤く、ピアノロールに赤い再生線がある。1の画面には追加曲線2本と第4・5小節のマーカーがある。2では追加曲線と第5小節のマーカーが隠れ、Mono ATと第4小節のマーカーが見える。本文の収録はWave/MIDI Export ToolbarでMIDIを待機させ、Play From Startから自然終了まで行った。本文と両図のSHA-256をWindows調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と照合した。[原版の調査記録](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#再生時の-variation-と-midi) · [図26](../../legacy/windows/docs/analysis/original-gui/figures/patcc-26-unlinked-var1-play.jpg) · [図27](../../legacy/windows/docs/analysis/original-gui/figures/patcc-27-unlinked-var2-play.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-39/reference.sha256)

D・L。UIF-06-38の復帰版と非表示版を複製した。初回の収録では、第5小節の3,456 tickに前のケースで鍵盤のC7を見て入力した試験音があり、キー96で出た。同梱HelpでC7は84、C5は60と確認した。Timelineに埋め込むPattern鍵盤のオクターブ表記を、同じTimelineのSequence鍵盤と同じ数え方に変更した。独立したPatternエディタでは既存の表記を保持した。[作業コピーの来歴](ui-fidelity-uif-06-21-2026-11-15.md) · [補正前のMIDI](../../local/evidence/ui-fidelity/UIF-06-39/baseline-var1.mid) · [同梱Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/pitchnamesandmidinumbers.htm#L87) · [埋め込みPattern鍵盤の描画](../../apps/desktop/src/editors/PatternRoll.cpp#L215) · [Sequence鍵盤の描画](../../apps/desktop/src/editors/Timeline.cpp#L410)

D・L。補正専用コピーで、上段・下段それぞれの試験音だけをC8行からC7行へ縦に移動し、保存した。開始、長さ、選択Variationを維持し、SGPで差が各ノートのMusic Valueの1バイトずつ（値として `0x8000` → `0x7000`）であることを確認した。この2件の補正を4つの収録用コピーに反映した。原版由来のノート、曲線、マーカー、参照先は維持した。補正前後のMIDIでは両チャンネルの該当するNote On／Offのキーだけが変わった。[11の補正後](../../local/evidence/ui-fidelity/UIF-06-39/calibration-11-c7.jpg) · [13の補正後](../../local/evidence/ui-fidelity/UIF-06-39/calibration-13-c7.jpg) · [SGPとMIDIの独立照合](../../local/evidence/ui-fidelity/UIF-06-39/verify.py)

## macOS Release版での照合

L。1280／900 ptで1／2を別々のプロセスに開いた。View > Wave/MIDI Export Toolbarで試行ごとの出力名を指定し、MIDIを待機させてPlay From Startを押した。再生中は13の該当番号が赤く、1では追加曲線2本と第5小節のマーカー、2では既存のMono ATと第4小節のマーカーを確認した。11の赤い番号は4試行とも1。自然終了は3.600秒・4,608 tickで、MIDI出力名が空に戻った。[1280 ptの1](../../local/evidence/ui-fidelity/UIF-06-39/wide-var1-playing.jpg) · [1280 ptの2](../../local/evidence/ui-fidelity/UIF-06-39/wide-var2-playing.jpg) · [900 ptの1](../../local/evidence/ui-fidelity/UIF-06-39/narrow-var1-playing.jpg) · [900 ptの2](../../local/evidence/ui-fidelity/UIF-06-39/narrow-var2-playing.jpg) · [2の試行中に11が1](../../local/evidence/ui-fidelity/UIF-06-39/wide-var2-upper-playing.jpg) · [自然終了](../../local/evidence/ui-fidelity/UIF-06-39/accessibility.json)

O・L。収録したSMFを別のスクリプトで読み、原版本文と同じ時間窓で数えた。各VariationのSMFは1280／900 ptで全バイト一致した。3,456 tick・キー84・Velocity 96のNote Onと3,647 tickのNote Offは13のVariation 1で確認した。13が2の試行では、別のコピーで11の2つの表示を2に固定した対照も収録した。対照では両チャンネルの第3小節の上昇が消え、13の全イベントは11が1の試行と一致した。[1のSMF](../../local/evidence/ui-fidelity/UIF-06-39/wide-var1.mid) · [2のSMF](../../local/evidence/ui-fidelity/UIF-06-39/wide-var2.mid) · [対照の11](../../local/evidence/ui-fidelity/UIF-06-39/control-upper-playing.jpg) · [対照のSMF](../../local/evidence/ui-fidelity/UIF-06-39/control.mid) · [イベント列とハッシュ](../../local/evidence/ui-fidelity/UIF-06-39/verification.json)

| 条件 | 第3小節のCC1（11／13、1,599〜2,176 tick） | 第4小節のCC1（11／13、2,438〜2,975 tick） | 13のNote On | 13の3,456 tick・キー84 |
| --- | ---: | ---: | ---: | --- |
| 原版の記録、13が1 | 27／27 | 0／32 | 8 | あり |
| 原版の記録、13が2 | 0／0 | 0／0 | 6 | なし |
| macOS、11が1・13が1 | 82／82 | 0／93 | 8 | あり |
| macOS、11が1・13が2 | 82／0 | 0／0 | 6 | なし |
| macOSの対照、11・13ともに2 | 0／0 | 0／0 | 6 | なし |

D・L。macOSの上昇は11と13で時刻・値が全件一致し、1,599 tickの25から2,147 tickの106まで出力した。13だけの下降は2,438 tickの114から2,950 tickの19まで出力した。Macの既存レンダラーは各曲線を長さに応じて分割し、連続する同じ整数値の送出を省く。原版本文の件数よりMacの件数が多いため、この試行では既存の補間を保持し、時間窓と最後に値が変化した時刻を記録した。参照先のローカルディレクトリと調査2コミットには原版の収録MIDI・WAVを確認できなかった。原版の個々のイベントの時刻・値、全ノートの音高、11の再生選択条件は未照合。[既存レンダラー](../../modules/engine/src/renderer.cpp#L877) · [イベント列](../../local/evidence/ui-fidelity/UIF-06-39/verification.json) · [原版の集計](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#再生時の-variation-と-midi)

L。ReleaseビルドとCTest 145件が成功した。5試行のモニターで48 kHzのCore Audio callback、DLS発音フレーム、収録ドロップ0を確認した。実音の録音・聴取、WAVの波形比較、物理MIDIはこのケースでは未実施。[Releaseビルド](../../local/evidence/ui-fidelity/UIF-06-39/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-39/ctest-final.log) · [モニターの照合](../../local/evidence/ui-fidelity/UIF-06-39/verification.json)

## 受入と残項目

図26・27の演奏表示と自然終了、13の追加曲線・マーカーの表示、CC1と試験音のVariationによる選別を受入。CC1の送出密度には差が残り、原版の11の再生選択条件は未照合。次は13を2で保存して別プロセスで開き、CCの展開と1への表示復帰を図28・29に沿って確認する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
