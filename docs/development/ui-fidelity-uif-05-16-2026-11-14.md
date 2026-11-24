# UIF-05-16 RegionのSample/PlaybackとWave設定の上書き

## 原版の観測

O。DirectMusic Producer 5.3.0.900のOcarinaで、Sample/Playbackを開いた直後とOverride Wave Settingsをオンにした画面を1枚ずつ目視した。Sample Lengthは81,438、Loopはオン、方式はForward、Startは29,198、Lengthは23,176。Allow Sample Truncationはオフで、Allow Sample Compressionはオン。Overrideを入れても値と選択は維持され、灰色だった操作部品が有効になる。同じRegionのRegionタブではRoot NoteがC#7に上書きされている。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-note-release.md#instrumentregionwave-の入口) · [Overrideオフ](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-12-region-sample-playback.jpg) · [Overrideオン](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-13-override-forward.jpg)

## 実装

L。Sample/Playbackの要約を、チェックボックス、ラジオボタン、サンプル数、Start／Lengthのスピン付き入力に置き換えた。OverrideオフではWaveの値を表示し、選択済みのForwardも点を残して灰色にする。オンにすると継承中の値から編集でき、オフに戻すとループと許可フラグをWaveから継承する。編集は文書の既存の履歴を通る。[Sample/Playback](../../apps/desktop/src/editors/ProducerProperties.cpp) · [ラジオボタンの描画](../../apps/desktop/src/appearance/ProducerLook.cpp)

D。ループと許可フラグは標準の `wsmp` を使う。許可のチェックは `NO_TRUNCATION` と `NO_COMPRESSION` のビットを反転して表示する。明示的なOverrideの状態はMac版独自の6バイトの `prlp` に記録する。これによりWaveと値が同じときもオンを復元でき、独立したRegionのRootなどを保持したままループだけ継承できる。マーカーのない既存DLPでは、RegionとWaveのループや許可フラグの実値の差から初期表示を決める。この判断はIで、Windows版のチェック状態の保存方式は未確認。[形式実装](../../modules/formats/src/dls_edit.cpp) · [Windows SDKのWSMPL](https://github.com/microsoft/win32metadata/blob/main/generation/WinSDK/RecompiledIdlHeaders/shared/dls1.h#L225-L249)

## macOS Release版の照合

macOS 15.6.1、Retina 2×で、UIF-05-15の合成Ocarinaを作業用に複製した。1280 ptでは継承時の灰色の表示からOverrideをオンにし、数値とForwardを引き継ぐことを確認した。保存後に別プロセスで開き、オン、81,438フレーム、Forward、29,198／23,176を確認した。F11で親に戻りC#7を再確認した。この入力のWaveは試料切り詰めを許可しているため、1280 ptではそのチェックが原版画像と異なる。[1280 ptの継承](../../local/evidence/ui-fidelity/UIF-05-16/main-inherited.jpg) · [1280 ptの上書き](../../local/evidence/ui-fidelity/UIF-05-16/main-enabled.jpg) · [別起動](../../local/evidence/ui-fidelity/UIF-05-16/reopen-enabled.jpg)

900 ptでは、原版画像の許可状態を照合するため、Waveの `wsmp.fulOptions` の下位1バイトだけを変更した対照を使った。Overrideを外して継承に戻し、切り詰めオフ、圧縮オン、Forwardと数値の灰色表示を確認した。Overrideを入れてStartをスピンで29,199に変更した後、外すと29,198に戻った。オフで保存し、保存ファイルのマーカーと標準のループ値を独立に読んだ。明示的なオフの別プロセスでのGUI確認は保留した。[900 ptの継承](../../local/evidence/ui-fidelity/UIF-05-16/narrow-flag-inherited.jpg) · [900 ptの上書き](../../local/evidence/ui-fidelity/UIF-05-16/narrow-flag-enabled.jpg) · [1サンプル変更](../../local/evidence/ui-fidelity/UIF-05-16/narrow-edit.jpg) · [Waveに復帰](../../local/evidence/ui-fidelity/UIF-05-16/narrow-back-to-wave.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-16/ax.json)

1280 ptのDLPでは `prlp` が加わり、従来の全チャンクの内容が一致した。900 ptのDLPでは `prlp` とRegionの許可ビットだけが変わった。両方でRegion Root 85、Wave Root 60、ループ範囲、リンク、162,876バイトのPCM、PROの全バイトを照合した。形式ライブラリの対照でLoop and Releaseの保存・再読込、Wave側のループ変更とPCM切り取りに対する継承、Rootの保持を確認した。ReleaseビルドとCTest 145件が成功した。[独立照合](../../local/evidence/ui-fidelity/UIF-05-16/verification.json) · [形式ライブラリの対照](../../local/evidence/ui-fidelity/UIF-05-16/check.cpp) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-05-16/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-16/ctest-release.log)

2枚の対象画面について、値の表示、編集可否、切替と保存を修正して受入。Mac版の浮動窓ではネイティブのタイトルが省略される。合成PCMを使ったGUIとファイルの照合で、音の録音・聴取は行っていない。原版資料には、Loop and Releaseで保存した文書を開くと灰色のForwardが表示され、録音にはRelease側の成分が残った例もある。右クリックの入口を次のケースで確認し、保存値・表示・発音の対応は後続で扱う。[原版の再読込と録音](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-note-release.md#読み直した-region-の表示と録音)
