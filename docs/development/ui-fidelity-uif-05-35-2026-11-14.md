# UIF-05-35 新規のMusic Time項目へのWaveループ継承

## 原版の観測

O。120 BPM・4/4・20小節のSegment1で、PChannel 1のVariation 1を単独表示して、Treeの `SfxCow.wvp` ファイル行からレイヤーaの `1:1:2:0` へドロップした。追加時からLoopはオン。開始は192クロック（125 ms）、長さは2,225クロック。項目のループは22,008〜33,010の11,003サンプルで、編集せず保存した `waih`／`wvcu` と一致した。選択したPartでPlay From Startを押すとVariation 1が赤になった。[ドロップ直後](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-31-add-wave-item.jpg) · [Loopの表示](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-32-new-item-loop.jpg) · [再生の表示](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-34-new-item-play.jpg) · [保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-document-loop.md#保存値)

## macOS Release版との照合

L。配布版の `SfxCow.wvp` のPCM、44.1 kHz・16-bit・monoの形式とGUIDを使い、検証用コピーに観測どおりのForwardループを `wsmp` で設定した。同梱の `smpl` はループ0件のまま保持した。20小節、4/4、120 BPM、PChannel 1／2のMusic Time Wave Partを持つ最小Projectを作り、両幅で同じ入力を開いた。調査時の凍結入力のバイト列は未入手。[配布版の出典と照合](ui-fidelity-uif-05-34-2026-11-14.md) · [検証入力の生成](../../local/evidence/ui-fidelity/UIF-05-35/fixture.cpp)

L。Variation 1のダブルクリックで単独表示にし、Treeのファイル行をレイヤーaへドロップした。1280／900 pt（2,560×1,656／1,800×1,656 px）両方で、選択された赤い波形とステータスの開始125 msを確認した。Wave PropertiesのLoopは追加直後からオン。Samplesの22,008／33,010／11,003と、原版画像と同じ `1:2:2:-1`／`1:2:4:-2`／`0:0:2:-1` が表示された。Music TimeのStart／Endは配置時刻を起点に換算し、参照元の灰色の値を各入力欄の直下に揃えた。元のPCM全体を追加するMacの共通操作でソースからループを継承する。部分選択の挿入と既存項目のループ値は従来の動作を使う。[1280 ptでのドロップ](../../local/evidence/ui-fidelity/UIF-05-35/main-final-drop.jpg) · [900 ptでのドロップ](../../local/evidence/ui-fidelity/UIF-05-35/narrow-final-drop.jpg) · [Loopの表示](../../local/evidence/ui-fidelity/UIF-05-35/narrow-final-loop.jpg)

L。プロパティを開いて読むだけで閉じ、File Saveで保存した。SGPのMusic Time、192クロック、2,225クロック、Variation 1、参照先GUID、`waih`／`wvcu` を独立に読み取った。SGPは両幅と別プロセスでの無変更保存後で全バイト一致し、WVPとPROも試験開始時と一致した。別起動の検証では新しいUI設定を使い、Variationの絞り込みは既定の全表示から始めた。[別起動のLoop](../../local/evidence/ui-fidelity/UIF-05-35/reopen-loop.jpg) · [独立検証](../../local/evidence/ui-fidelity/UIF-05-35/verification.json)

L。両幅および別起動で、Play From Start後にVariation 1が赤くなり、停止で黒に戻った。48 kHzのCore Audio callbackで各24,208／18,576／25,744 Waveフレームと欠落0件を確認した。別起動の範囲書き出しは0〜2秒のステレオPCM。先頭6,000フレームは無音で、開始後の2区間を配布PCMから独立に計算した249.501 ms周期の波形と照合し、左右とも相関0.9990以上だった。同じ位置のループなしのPCMとの相関は絶対値0.028未満。音響録音・聴取とWindows原版での再読込は未実施。[1280 ptの再生中](../../local/evidence/ui-fidelity/UIF-05-35/main-final-playing.jpg) · [900 ptの再生中](../../local/evidence/ui-fidelity/UIF-05-35/narrow-final-playing.jpg) · [900 ptの停止後](../../local/evidence/ui-fidelity/UIF-05-35/narrow-final-stop.jpg) · [書き出しWAV](../../local/evidence/ui-fidelity/UIF-05-35/reopen.wav)

修正して受入。原版のスピンボタン、Wave Partのラベルと色、トラック内のグリッド密度には差が残る。このケースで赤表示を照合した対象はPrimaryのWave Part選択で、Pattern同期とSecondaryの表示は未検証。Release CTest 145件成功。次はWaveエディターで参照元のループ端をドラッグし、終点だけをUndoする。[Release CTest](../../local/evidence/ui-fidelity/UIF-05-35/ctest-release.log)
