# UIF-06-34 リンク中のPattern再生とMod Wheel

## 原版の図と入力

O。図13を目視した。上下のMod Wheel行に第3小節の上昇曲線があり、L13のVariation 1が赤字で、再生位置線が第3小節を通る。原版記録ではPlay From Startから自然終了し、収録MIDIではチャンネル13に上昇が出た。同じ試行でチャンネル11のノート列は異なり、同時刻の上昇はなかった。本文と図のSHA-256はコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の内容と一致した。本文が参照する `ssbird-linked.mid` は指定コミットとローカルの作業資料に見つからず、原版のMIDIイベントは記録本文で照合した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#リンク中の-var-switch-point-と表示する-variation) · [図13](../../legacy/windows/docs/analysis/original-gui/figures/patcc-13-linked-play.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-34/reference.sha256)

D。UIF-06-33のVariation 1復帰版を使用した。L11の2表示はマスク3／3、L13は1。共有Partの27ノート・231曲線・マーカー2レコードのうち、今回のSineはマスク1、開始1,599 tick、長さ577 tick、終端2,176 tick、25→106。原版の凍結入力実物は未取得。[入力の来歴](ui-fidelity-uif-06-33-2026-11-15.md)

## macOS Release版の照合

L。変更前のPlay From StartをMIDIに収録し、両チャンネルでノートが出てMod Wheelが出ていないことを確認した。埋め込みPatternの各PartRefについて、ノートに使ったVariationと同じマスクに該当する曲線を、その参照のPChannelとTrack Groupで再生準備に追加した。曲線の時刻・形・長さ・値・Reset設定を保持する。共有Partを編集せず、各参照の複数表示でも曲線は一度だけ送る。既存のコントローラー処理で扱える曲線がVariation候補に入る。[再生準備](../../apps/desktop/src/playback/SegmentPlayback.cpp#L468) · [Variation候補](../../apps/desktop/src/playback/StylePlayback.cpp#L45) · [変更前のMIDI](../../local/evidence/ui-fidelity/UIF-06-34/baseline.mid)

L。1280 ptと900 ptの別プロセスで、Wave/MIDI Export Toolbarから収録を待機させ、Play From Startを押した。上下のMod Wheel行、L13の赤い「1」、第3小節へ進む赤い位置線、3.600秒での自然終了と収録完了を確認した。別の再生で上段も確認し、両幅でL11の赤字はVariation 1だった。[1280 ptの第3小節](../../local/evidence/ui-fidelity/UIF-06-34/wide-playing-bar3.jpg) · [900 ptの第3小節](../../local/evidence/ui-fidelity/UIF-06-34/narrow-playing-bar3.jpg) · [900 ptのL11](../../local/evidence/ui-fidelity/UIF-06-34/narrow-l11-playing.jpg) · [900 ptの収録完了](../../local/evidence/ui-fidelity/UIF-06-34/narrow-ended.jpg)

L・D。両幅のSMFは768 PPQで全バイト一致した。チャンネル11・13の第3小節でCC1が1,599 tickの25から始まり、2,147 tickで106に達した。Sineを整数化して同じ値の再送を省くため、106は保存上の終端2,176 tickまで保持される。値が変わる82イベントを保存値から独立に計算し、時刻・番号・値を照合した。変更前後で両チャンネルのNote On／Off列は一致し、後半の既存Mod Wheelも出た。[1280 ptのMIDI](../../local/evidence/ui-fidelity/UIF-06-34/wide.mid) · [900 ptのMIDI](../../local/evidence/ui-fidelity/UIF-06-34/narrow.mid) · [MIDIと画面の検証](../../local/evidence/ui-fidelity/UIF-06-34/verification.json)

L・D。原版記録のチャンネル差を調べるため、別の作業コピーでL11をVariation 2に固定し、L13はVariation 1のまま収録した。L11の両表示の赤い「2」とL13の赤い「1」を確認した。第3小節の上昇はチャンネル13に残り、チャンネル11では消えた。チャンネル11のノート列は変わり、Mono ATと後半の既存CC1が出た。チャンネル13のノート列と上昇は両幅の試行と一致した。保存差はL11の2つのマスクの各1バイトだけだった。[L11のVariation 2](../../local/evidence/ui-fidelity/UIF-06-34/control-playing-1.jpg) · [L13のVariation 1](../../local/evidence/ui-fidelity/UIF-06-34/control-playing-measure3.jpg) · [対照のMIDI](../../local/evidence/ui-fidelity/UIF-06-34/control.mid)

L・D。両幅のプロジェクト全22ファイルはそれぞれ入力と一致した。SGP内のノート・曲線・マーカーと共有GUIDは対照試行でも保持した。48 kHzのCore Audio callbackでDLSフレームとMIDI収録ドロップ0を確認した。内部のDLS合成ではCC1の変調を適用しておらず、48 kHzステレオの範囲WAVは前回と全バイト一致した。既存のPattern TrackテストにPartRefごとの曲線、反復、Group、Resetと元データの保持を追加し、Release CTestは145件成功した。[検証スクリプト](../../local/evidence/ui-fidelity/UIF-06-34/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-34/ctest-release.log)

## 受入と残項目

図13の再生表示、L13の上昇、VariationごとのPChannel別送出、自然終了、別起動を受入。マスク3／3と1で再生したMacのL11はVariation 1を選び、原版記録の一試行とチャンネル11の結果が異なる。原版のVariation選択条件とMIDI実物、物理MIDI、実音、Var Switch Pointでの再生中の切替は未照合。次は図14・15のUnlink Part Referenceと解除直後の表示・保存を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
