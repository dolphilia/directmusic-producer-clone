# UIF-05-58 開いているWaveと新しく開くWaveのSnap To Zero

## 原版の観測

O。再読込後のAlarmをオンにしても、開いていたCowはSnapオフを保った。Cowは終点検索後のLoop and Releaseで、Start 25,541、End 25,875、Length 335、Selection 0〜0だった。その後、初めて開いたRoosterではSnapがオンだった。Roosterの画像はZoom 1:128、44,100 Hz・16 bit・mono・92,934サンプルで、Loopオフを表示している。最後のCowはSnapオンで、終点42,921とLength 17,381が戻り、14,853に赤いカーソルがある。3枚を目視し、切替順は調査本文を参照した。[Cowのオフ保持](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-70-cow-keeps-snap-off.jpg) · [初めて開いたRooster](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-71-rooster-fresh-snap.jpg) · [Cowの復元](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-76-cow-snap-restored.jpg) · [原版の操作順](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-editor-loop-options.md#保存で復元される値とエディターの状態)

## macOS Release版の変更と照合

L。修正前は開いている各Waveが共通のSnap値を参照していたため、AlarmをオンにするとCowもオンになった。Waveエディターは作成時にそのプロセスの既定値を受け取り、開いている間は自身の値を持つようにした。メニューで切り替えると操作中のWaveに適用し、以後開くWaveの既定値も更新する。波形のクリック、ドラッグ、選択を使うループ操作は操作中のWaveの値を参照する。[修正前のCow](../../local/evidence/ui-fidelity/UIF-05-58/before-cow-after-alarm.jpg) · [エディターの作成](../../apps/desktop/src/Main.cpp#L3785) · [切替処理](../../apps/desktop/src/editors/WaveEditor.cpp#L600)

L。UIF-05-57の試験用Projectに取得済みの原版SfxRooster.wvpを追加した。1280／900 ptの各プロセスでCowをオフにしてProjectを閉じ、同じPROを開き直した。Cowはオフのまま、Selection 0〜0からFind Best Loop Endを実行してEnd 25,875・Length 335になった。初めて開いたAlarmもオフで、そこでオンにしてもCowはオフを維持した。初めて開いたRoosterはオンだった。Cowに戻り、UndoでEnd 42,921・Length 17,381を復元してから、Snapもオンに戻した。900 ptでは同じドラッグがオフ時に22,016〜33,024、オン時に22,008〜33,010を選び、最後に14,853の赤いカーソルを再現した。[1280 ptのCow](../../local/evidence/ui-fidelity/UIF-05-58/main-cow-after-alarm.jpg) · [1280 ptのRooster](../../local/evidence/ui-fidelity/UIF-05-58/main-rooster-128-menu.jpg) · [900 ptのCow](../../local/evidence/ui-fidelity/UIF-05-58/narrow-cow-after-alarm.jpg) · [900 ptのRooster](../../local/evidence/ui-fidelity/UIF-05-58/narrow-rooster-128-menu.jpg) · [900 ptの復元](../../local/evidence/ui-fidelity/UIF-05-58/narrow-cow-restored-cursor-menu.jpg)

修正して受入。PRO、3つのWVP、2つのSGPは両幅で全バイト一致し、通常終了した。ReleaseのビルドとCTest 145件が成功した。MacのRoosterは初めて開いた時点でSnapオンを確認し、比較画像は1:64から1:128に1段縮小して採取した。ループなしのRoosterのClone LoopにもAlarmと同じ表示差があり、原版で実行時の結果は未観測のため保留とする。Snapオフで終了した後の初期値はUIF-04-88で受入済みで、今回の修正版ではUIF-05-59で再確認する。[検証結果](../../local/evidence/ui-fidelity/UIF-05-58/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-58/ctest-release.log) · [前回の別起動比較](ui-fidelity-uif-04-88-2026-11-14.md)
