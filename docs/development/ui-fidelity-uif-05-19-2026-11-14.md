# UIF-05-19 RegionのForwardとLoop and Releaseを切り替えて保存する

## 原版の観測

O。DirectMusic Producer 5.3.0.900の画像3枚を目視した。Sample/PlaybackのOverride Wave SettingsとLoopがオンの状態で、ForwardからLoop and Releaseへラジオ選択を変更する。両状態でSample Lengthは81,438、Startは29,198、Lengthは23,176。Allow Sample Truncationはオフ、Allow Sample Compressionはオン。Propertiesを閉じた保存時の画面では、OcarinaのInstrument ArticulationにAttack 0.001秒とRelease 1.200秒、青い減衰線が残る。調査資料の原版DLP同士の差は、Regionの `wsmp` のループ種別0→1の1バイト（0起点の186）。[原版の記録](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-note-release.md#同じノートと範囲で保存再生) · [Forward](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-32-forward-props-before-toggle.jpg) · [Loop and Release](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-33-loop-and-release.jpg) · [保存時のInstrument Editor](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-35-save-loop-and-release.jpg)

## macOS Release版の操作と保存

L。UIF-05-18で保存した合成Ocarinaを複製し、macOS 15.6.1、Retina 2×の1280／900 ptで照合した。両幅でTreeのC6〜D#9からF11でPropertiesを開き、Sample/PlaybackでOverrideをオンにした。Forwardのまま浮動窓を閉じてCommand-Sを実行した。1280 ptでは再び開いてLoop and Releaseをクリックした。900 ptではForwardをマウスでフォーカスし、右矢印でLoop and Release、左矢印でForwardに戻し、もう一度右矢印で選択した。ラジオの選択とフォーカスが一緒に移動し、両幅でStartとLengthを保持した。浮動窓を閉じてCommand-Sし、親のOcarina、Root C#7、Release 1.200秒を確認した。[1280 ptのForward](../../local/evidence/ui-fidelity/UIF-05-19/main-forward.jpg) · [1280 ptのLoop and Release](../../local/evidence/ui-fidelity/UIF-05-19/main-loop-and-release.jpg) · [900 ptで右矢印後](../../local/evidence/ui-fidelity/UIF-05-19/narrow-loop-and-release.jpg) · [親へ戻って保存](../../local/evidence/ui-fidelity/UIF-05-19/main-release-parent.jpg)

各幅のForwardとLoop and Releaseをそれぞれ別プロセスで開いた。4回ともOverrideオン、保存したラジオの選択とループ範囲、Instrument EditorのAttack／Releaseを復元した。親の画像は2560×1656／1800×1656 px、浮動窓は782×464 px。保存と復元に既存の実装を使用した。[Forwardの別起動](../../local/evidence/ui-fidelity/UIF-05-19/main-forward-reopen.jpg) · [Loop and Releaseの別起動](../../local/evidence/ui-fidelity/UIF-05-19/narrow-release-reopen.jpg) · [900 ptの親](../../local/evidence/ui-fidelity/UIF-05-19/narrow-release-reopen-parent.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-19/ax.json)

D。両幅のForward同士、Loop and Release同士はそれぞれ全バイト一致。ForwardとLoop and Releaseの差は163,554バイト中、Regionの `wsmp` のループ種別0→1の1バイト（0起点の212）。Region Root 85、Wave Root 60、WaveのForward、Regionの音域・速度域・Waveリンク、Articulation、81,438フレームのPCM、PROを保持した。両条件でMac版独自の `prlp` にOverrideオンを記録している。Release CTestは145件成功した。[独立照合](../../local/evidence/ui-fidelity/UIF-05-19/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-19/ctest-release.log)

切替、保存、復元を既存実装で確認して受入。原版には別のLoop and Release試験用DLPを読み直した際、保存種別1に対し灰色のForwardが表示された記録がある。Macは今回の保存種別をそのままラジオに復元する。比較にはReleaseとループ範囲を揃えた合成PCMを使った。Note Off後の再生比較と実音の録音・聴取は今回の照合に含まない。[原版の再読込時の差](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-note-release.md#読み直した-region-の表示と録音)
