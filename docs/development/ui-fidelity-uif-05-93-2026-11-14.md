# UIF-05-93 Waveファイル行を既存のAlarmと同じ時刻へドロップする

O。図35・37・38を個別に目視した。PChannel 1のレイヤーaでSfxAlarmがある第4小節の位置へ、参照済みのSfxCow.wvpのファイル行をドラッグした。表示1でAlarmが見えるとき、表示2でAlarmが隠れるとき、表示2のまま同時刻の空きレイヤーbへ落としたときのいずれも追加されなかった。3枚とも第3小節のSfxCowが赤く選択され、位置線とOffset 0.533秒は第1小節に残った。原版の別の調査でも同じ時刻のa・bで不成立、別時刻の空きbで成立した。原版のドラッグ中のカーソルと、不成立のすべての条件は未確定。[図35](../../legacy/windows/docs/analysis/original-gui/figures/wavetree-35-one-cow-file-visible-a.jpg) · [図37](../../legacy/windows/docs/analysis/original-gui/figures/wavetree-37-two-cow-file-hidden-a.jpg) · [図38](../../legacy/windows/docs/analysis/original-gui/figures/wavetree-38-two-cow-file-empty-b.jpg) · [別の原版調査](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-drop-overlap.md#variation-未選択別レイヤー複数選択)

L。UIF-05-87の表示1のProjectを複製した。第3小節のSfxCowは所属1・2で、第4小節のAlarmは所属1、物理9,600〜11,848 tick。macOS 15.6.1のRelease、Retina 2×で確認した。変更前は表示1でAlarm上に新しいCowが加わり、選択と位置線が6.875秒へ移った。同じレイヤーだけを検査する試作では表示中・非表示のaで未追加になったが、同時刻のbにCowが加わった。[変更前の結果](../../local/evidence/ui-fidelity/UIF-05-93/before-visible.jpg) · [レイヤーだけを検査した試作](../../local/evidence/ui-fidelity/UIF-05-93/wide-other-layer.jpg)

L。Music TimeでWaveファイル行をドロップするとき、同じWave Part内の既存項目の配置区間を調べる。表示Variationやドロップ先のレイヤーを問わず、ポインター位置またはSnapで補正した開始位置が区間に入ると追加を受け付けない。ガイドの表示と解放時に同じ判定を使う。この条件は原版の複数の観測から採用した近似。今回はマウス解放後の画面と保存値を検証した。[判定の実装](../../apps/desktop/src/editors/Timeline.cpp#L1578)

L。1280／900 ptで、表示中のa、非表示のa、同時刻のbのいずれも未追加。既存のCowは赤いままで、Macで選択時に置いた位置線を保持した。Offsetは5.058／5.139秒で、原版画像の第1小節の位置とは異なる。表示2で保存すると、既存CowとAlarm 3件を含むWave項目4件は入力と同一で、両幅のSGPは既存の表示2の照合資料と全バイト一致した。[表示中](../../local/evidence/ui-fidelity/UIF-05-93/final-wide-visible.jpg) · [非表示](../../local/evidence/ui-fidelity/UIF-05-93/final-wide-hidden.jpg) · [同時刻のb](../../local/evidence/ui-fidelity/UIF-05-93/final-narrow-other-layer.jpg) · [保存値と画素の照合](../../local/evidence/ui-fidelity/UIF-05-93/verification.json)

L。表示2で第5小節の空き時刻にあるbへ落とすと追加できた。両幅のSGPは全バイト一致し、追加したCowの所属は2、レイヤーb、物理開始12,864、論理開始12,288、長さ2,225 tick。既存4項目はそのまま保存され、900 ptの別起動でもbのCowとPropertiesのStart `5:1:4:0` を確認した。[空き時刻のb](../../local/evidence/ui-fidelity/UIF-05-93/final-wide-free-b.jpg) · [別起動](../../local/evidence/ui-fidelity/UIF-05-93/reopen-b.jpg) · [別起動のStart](../../local/evidence/ui-fidelity/UIF-05-93/reopen-properties.jpg)

3条件の操作を修正して受入。原版のすべてのドロップ成立条件は保留。Release CTest 145件成功。[Release CTest](../../local/evidence/ui-fidelity/UIF-05-93/ctest-release.log)
