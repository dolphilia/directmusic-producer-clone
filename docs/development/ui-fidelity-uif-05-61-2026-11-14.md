# UIF-05-61 Clock TimeのSfxCow項目とWave参照一覧

## 原版の観測

O。SfxCowを選びF11で開く391×200 pxのWave Propertiesを5枚で確認した。WaveタブはMin・Sec・Grid・Msの順で、Clock TimeではGridを入力できない。Endは1秒448 ms、Lengthは63,870 samples、Sourceは63,868 samples。Endの鍵は開き、Lengthの鍵は閉じている。Offset Byの欄は画像の下端で一部途切れている。参照の一覧はFarmGameProject名付きでSfxAlarm、SfxCougar、SfxCow、SfxRooster、SfxSheep、SfxWolfの順で、Escの後もCowを保持した。[Waveタブ](../../legacy/windows/docs/analysis/original-gui/figures/wave-09-cow-wave-tab.jpg) · [参照一覧](../../legacy/windows/docs/analysis/original-gui/figures/wave-10-cow-reference-list.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-editing.md#項目と-part-のプロパティ)

O。Loopオフの割当範囲は0〜63,867、Length 63,868で、時刻欄とサンプル欄は灰色。PerformanceはAttenuationとFine Tuneおよび各Rangeが0で、Don't Cut OffとLoop Independent of Segmentは未チェック。Variationsは8列×4段で全32件がチェックされている。[Loop](../../legacy/windows/docs/analysis/original-gui/figures/wave-12-cow-loop-tab.jpg) · [Performance](../../legacy/windows/docs/analysis/original-gui/figures/wave-13-cow-performance-tab.jpg) · [Variations](../../legacy/windows/docs/analysis/original-gui/figures/wave-14-cow-variations-tab.jpg)

## macOS Release版の変更と照合

L。F11の浮動Propertiesを391 pt幅にし、角のあるタブと原版に沿う列配置に変更した。Clock TimeではMin・Sec・Grid・Msに分け、数値スピンと無効なGrid、End／Lengthの鍵、元と配置後のサンプル数を表示する。変更していない時刻は元の100 ns値を通し、時刻スピンは他の欄に繰り上げ・繰り下げる。Performanceは4本のスライダーとdB／半音の数値表示、Variationsは名前と8列×4段のチェックを表示する。参照候補はプロジェクト名付きで波形名順に並べ、項目IDは元の参照先に結び付けた。[修正前のWaveタブ](../../local/evidence/ui-fidelity/UIF-05-61/before-wave.jpg) · [時刻欄](../../apps/desktop/src/editors/WaveEditor.cpp#L48) · [参照の並べ替え](../../apps/desktop/src/editors/WaveEditor.cpp#L1200) · [浮動シートの配置](../../apps/desktop/src/editors/WaveEditor.cpp#L1667)

L。1280／900 ptの独立したRelease起動で原版FarmGameProjectのSfxCowを選び、F11から4タブを照合した。WaveのEnd、両サンプル数、Loopオフの灰色の範囲、Performanceの4つのゼロ値と2つの未チェック、全32 Variationが一致。候補6件の順序とCowの選択、Escで閉じた後のCow保持も両幅で一致した。900 ptでEndのMsを448から449へ進めてRevertで448へ復元した。両幅で無変更のApply Placementを実行し、保存確認なしで通常終了した。RIFFを独立に読み、時間長14,483,039（100 ns単位）と44,100 Hzの元PCMからサンプル表示を照合した。原版入力21ファイルは両幅で全バイト一致し、Release CTest 145件が成功した。[1280 ptのWave](../../local/evidence/ui-fidelity/UIF-05-61/main-wave.jpg) · [900 ptの候補一覧](../../local/evidence/ui-fidelity/UIF-05-61/narrow-sources.jpg) · [900 ptのLoop](../../local/evidence/ui-fidelity/UIF-05-61/narrow-loop.jpg) · [900 ptのPerformance](../../local/evidence/ui-fidelity/UIF-05-61/narrow-performance.jpg) · [900 ptのVariations](../../local/evidence/ui-fidelity/UIF-05-61/narrow-variations.jpg) · [表示と保存値の検証](../../local/evidence/ui-fidelity/UIF-05-61/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-61/ctest-release.log)

今回の表示と操作を修正して受入。MacではOffset Byと既存のApply Placement・Revert Placement・Open Wave、和音や拍子に依存する項目用の編集経路を残すため、シートはタイトル込みで約274 ptの高さがある。LoopのSamples欄とPerformanceの数値欄には原版の上下スピンがなく、フィールド入力とPerformanceのスライダーで操作する。Clock TimeのBelongs Toは灰色の4欄を表示する。ヘッダー側のPropertiesへの切替はUIF-05-62で照合する。
